import json
import secrets
from datetime import datetime, timedelta, timezone

from fastapi import APIRouter, Depends, Header, HTTPException, Query
from pydantic import BaseModel
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.config import settings
from app.core.database import get_session
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.devices.auth import is_device_authenticated
from app.devices.models import Device, DeviceStatus, DeviceMode, DevicePairing, DeviceCommand
from app.devices.schemas import (
    DeviceCreate, DeviceUpdate, DeviceResponse, DeviceListResponse,
    PairingResponse, PairingStart, PairingConfirm,
    LinkByCodeRequest, DeviceRequestCode, DeviceCodeResponse,
    DeviceCommandRequest, DeviceCommandResponse,
    DeviceBootstrapRequest, DeviceBootstrapFirmware, DeviceBootstrapResponse,
)
from app.mqtt.client import mqtt_service

router = APIRouter(prefix="/api/v1/devices", tags=["devices"])

PAIRING_TTL_SECONDS = 300


def _generate_pairing_code() -> str:
    return "".join(secrets.choice("0123456789") for _ in range(6))


async def _get_owned_device(
    session: AsyncSession,
    identifier: str | int,
    user_id: int,
) -> Device:
    cond = (Device.device_id == str(identifier))
    if isinstance(identifier, int) or (isinstance(identifier, str) and identifier.isdigit()):
        cond = cond | (Device.id == int(identifier))

    device = (await session.execute(
        select(Device)
        .join(DevicePairing, DevicePairing.device_id == Device.id)
        .where(
            cond,
            DevicePairing.user_id == user_id,
            DevicePairing.is_active.is_(True),
        )
        .limit(1)
    )).scalar_one_or_none()

    if not device:
        raise HTTPException(status_code=404, detail="Device not found")
    return device


def _device_response(device: Device) -> DeviceResponse:
    return DeviceResponse(
        id=device.id,
        device_id=device.device_id,
        name=device.name,
        status=device.status.value,
        mode=device.mode.value,
        firmware_version=device.firmware_version,
        ip_address=device.ip_address,
        last_seen=device.last_seen,
        is_active=device.is_active,
        is_paired=True,
        created_at=device.created_at,
    )


# ——— Device CRUD ———


@router.post("", response_model=DeviceResponse, status_code=201)
async def register_device(
    data: DeviceCreate,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    existing = (await session.execute(
        select(Device).where(Device.device_id == data.device_id)
    )).scalar_one_or_none()

    if existing:
        raise HTTPException(status_code=409, detail="Device ID already registered")

    device = Device(
        device_id=data.device_id,
        name=data.name,
        firmware_version=data.firmware_version,
        status=DeviceStatus.UNPAIRED,
        mode=DeviceMode.LEARNING,
    )
    session.add(device)
    await session.flush()
    await session.refresh(device)

    return DeviceResponse(
        id=device.id,
        device_id=device.device_id,
        name=device.name,
        status=device.status.value,
        mode=device.mode.value,
        firmware_version=device.firmware_version,
        is_active=device.is_active,
        is_paired=False,
        created_at=device.created_at,
    )


@router.get("", response_model=DeviceListResponse)
async def list_devices(
    status: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    rows = (await session.execute(
        select(Device)
        .join(DevicePairing, DevicePairing.device_id == Device.id)
        .where(
            DevicePairing.user_id == current_user.id,
            DevicePairing.is_active.is_(True),
        )
        .distinct()
        .order_by(Device.created_at.desc())
    )).scalars().all()

    items = [_device_response(d) for d in rows if not status or d.status.value == status]

    return DeviceListResponse(total=len(items), items=items)


@router.get("/{device_identifier}", response_model=DeviceResponse)
async def get_device(
    device_identifier: str,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = await _get_owned_device(session, device_identifier, current_user.id)
    return _device_response(device)


@router.patch("/{device_identifier}", response_model=DeviceResponse)
async def update_device(
    device_identifier: str,
    data: DeviceUpdate,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = await _get_owned_device(session, device_identifier, current_user.id)

    if data.name is not None:
        device.name = data.name
    if data.mode is not None:
        device.mode = DeviceMode(data.mode)
    if data.is_active is not None:
        device.is_active = data.is_active

    session.add(device)
    await session.flush()
    await session.refresh(device)

    return _device_response(device)


# ——— Pairing ———


async def _start_pairing(
    device: Device,
    session: AsyncSession,
    current_user: User,
) -> PairingResponse:
    owner = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.is_active.is_(True),
        )
        .limit(1)
    )).scalar_one_or_none()

    if owner:
        if owner.user_id == current_user.id:
            raise HTTPException(status_code=409, detail="Device is already paired to your account")
        raise HTTPException(status_code=409, detail="Device is already paired")

    now = datetime.now(timezone.utc)
    pending = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.user_id == current_user.id,
            DevicePairing.is_active.is_(False),
            DevicePairing.unpaired_at.is_(None),
        )
    )).scalars().all()
    for old_pairing in pending:
        old_pairing.unpaired_at = now

    code = _generate_pairing_code()
    pairing = DevicePairing(
        device_id=device.id,
        user_id=current_user.id,
        pairing_code=code,
        is_active=False,
        expires_at=now + timedelta(seconds=PAIRING_TTL_SECONDS),
    )
    session.add(pairing)
    await session.flush()

    published = await mqtt_service.publish(device.device_id, "pair", {"code": code})
    if not published:
        raise HTTPException(status_code=503, detail="Unable to contact device")

    return PairingResponse(
        device_id=device.id,
        expires_in_seconds=PAIRING_TTL_SECONDS,
    )


@router.post("/pair", response_model=PairingResponse)
async def initiate_pairing_by_device_id(
    data: PairingStart,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = (await session.execute(
        select(Device).where(Device.device_id == data.device_id).with_for_update()
    )).scalar_one_or_none()
    if not device:
        raise HTTPException(status_code=404, detail="Device not found")
    return await _start_pairing(device, session, current_user)


async def _find_device(session: AsyncSession, identifier: str | int) -> Device:
    cond = (Device.device_id == str(identifier))
    if isinstance(identifier, int) or (isinstance(identifier, str) and identifier.isdigit()):
        cond = cond | (Device.id == int(identifier))
    device = (await session.execute(
        select(Device).where(cond).with_for_update()
    )).scalar_one_or_none()
    if not device:
        raise HTTPException(status_code=404, detail="Device not found")
    return device


@router.post("/{device_identifier}/pair", response_model=PairingResponse)
async def initiate_pairing(
    device_identifier: str,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = await _find_device(session, device_identifier)
    return await _start_pairing(device, session, current_user)


@router.post("/{device_identifier}/pair/confirm")
async def confirm_pairing(
    device_identifier: str,
    data: PairingConfirm,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = await _find_device(session, device_identifier)

    owner = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.is_active.is_(True),
        )
        .limit(1)
    )).scalar_one_or_none()
    if owner:
        if owner.user_id == current_user.id:
            raise HTTPException(status_code=409, detail="Device is already paired to your account")
        raise HTTPException(status_code=409, detail="Device is already paired")

    now = datetime.now(timezone.utc)
    pairing = (await session.execute(
        select(DevicePairing)
        .where(
            DevicePairing.device_id == device.id,
            DevicePairing.user_id == current_user.id,
            DevicePairing.pairing_code == data.pairing_code,
            DevicePairing.is_active.is_(False),
            DevicePairing.unpaired_at.is_(None),
            DevicePairing.expires_at.is_not(None),
            DevicePairing.expires_at > now,
        )
        .order_by(DevicePairing.id.desc())
        .limit(1)
    )).scalar_one_or_none()

    if not pairing:
        raise HTTPException(status_code=400, detail="Invalid or expired pairing code")

    pairing.is_active = True
    pairing.paired_at = now
    device.status = DeviceStatus.ONLINE
    session.add(pairing)
    session.add(device)
    await session.flush()

    return {"status": "ok", "message": f"Device {device.name} paired successfully"}


# ——— Universal Code-Based Pairing & Bootstrap (IoT Console, Website) ———

UNCLAIMED_PAIRING_CODES: dict[str, dict] = {}


def _resolve_public_mqtt_uri() -> str:
    if settings.PUBLIC_MQTT_URI:
        return settings.PUBLIC_MQTT_URI.strip()
    scheme = "mqtts" if settings.MQTT_TLS else "mqtt"
    return f"{scheme}://{settings.MQTT_HOST}:{settings.MQTT_PORT}"


def _version_tuple(version: str | None) -> tuple[int, ...]:
    if not version:
        return (0,)
    parts = []
    for seg in version.strip().lstrip("vV").split("."):
        digits = "".join(ch for ch in seg if ch.isdigit())
        parts.append(int(digits) if digits else 0)
    return tuple(parts) or (0,)


@router.post("/bootstrap", response_model=DeviceBootstrapResponse)
async def bootstrap_device(
    data: DeviceBootstrapRequest,
    x_nara_device_token: str | None = Header(default=None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    """Dynamic boot config & activation endpoint (Xiaozhi OTA/config pattern).

    ESP32 calls this once after Wi-Fi connects to receive dynamic MQTT URI,
    pairing status (auto-generating a 6-digit activation code if unpaired),
    and OTA firmware metadata.
    """
    now = datetime.now(timezone.utc)
    device = (await session.execute(
        select(Device).where(Device.device_id == data.device_id)
    )).scalar_one_or_none()

    if not device:
        device = Device(
            device_id=data.device_id,
            name=f"Konsol {data.device_id}",
            status=DeviceStatus.UNPAIRED,
            mode=DeviceMode.LEARNING,
            firmware_version=data.firmware_version,
            last_seen=now,
        )
        session.add(device)
        await session.flush()
        await session.refresh(device)
    else:
        if data.firmware_version:
            device.firmware_version = data.firmware_version
        device.last_seen = now
        if data.mac_address:
            meta = dict(device.metadata_ or {})
            meta["mac_address"] = data.mac_address
            device.metadata_ = meta
        session.add(device)
        await session.flush()

    active_pairing = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.is_active.is_(True),
        ).limit(1)
    )).scalar_one_or_none()

    paired = active_pairing is not None
    pairing_code: str | None = None
    paired_user_info = None
    if paired:
        from app.education.models import UserProgress
        from app.practice.models import PracticeSession
        from app.devices.schemas import DeviceBootstrapUser
        paired_user = (await session.execute(
            select(User).where(User.id == active_pairing.user_id)
        )).scalar_one_or_none()
        if paired_user:
            lvl = (paired_user.education_level or "").strip()
            if paired_user.grade and lvl and "-" not in lvl:
                lvl = f"{lvl}-{paired_user.grade}"
            completed_mats = (await session.execute(
                select(func.count(UserProgress.id)).where(
                    UserProgress.user_id == paired_user.id,
                    UserProgress.completed.is_(True),
                )
            )).scalar() or 0
            completed_quizzes = (await session.execute(
                select(func.count(PracticeSession.id)).where(
                    PracticeSession.user_id == paired_user.id,
                    PracticeSession.completed_at.is_not(None),
                )
            )).scalar() or 0
            xp = int(completed_mats) * 20 + int(completed_quizzes) * 30
            paired_user_info = DeviceBootstrapUser(
                name=paired_user.name,
                education_level=lvl or "UMUM",
                grade=paired_user.grade,
                xp=xp,
                streak_days=max(1, int(completed_mats) + int(completed_quizzes)),
            )
    else:
        # Reuse valid unexpired code if one already exists for this device
        for existing_code, entry in list(UNCLAIMED_PAIRING_CODES.items()):
            if entry["expires_at"] <= now:
                del UNCLAIMED_PAIRING_CODES[existing_code]
            elif entry["device_id"] == device.device_id:
                pairing_code = existing_code
                break
        if not pairing_code:
            pairing_code = _generate_pairing_code()
            UNCLAIMED_PAIRING_CODES[pairing_code] = {
                "device_id": device.device_id,
                "id": device.id,
                "expires_at": now + timedelta(seconds=PAIRING_TTL_SECONDS * 2),
            }

    # Only echo configured token if caller already authenticates or in dev mode
    resolved_token: str | None = None
    try:
        configured_tokens = json.loads(settings.DEVICE_AUTH_TOKENS or "{}")
    except (TypeError, ValueError):
        configured_tokens = {}
    if isinstance(configured_tokens, dict):
        expected = configured_tokens.get(device.device_id)
        if isinstance(expected, str) and (
            is_device_authenticated(device.device_id, x_nara_device_token)
            or settings.APP_ENV != "production"
        ):
            resolved_token = expected

    latest_ver = settings.LATEST_FIRMWARE_VERSION or "0.1.0"
    update_available = bool(
        settings.LATEST_FIRMWARE_URL
        and _version_tuple(latest_ver) > _version_tuple(data.firmware_version)
    )

    return DeviceBootstrapResponse(
        device_id=device.device_id,
        api_url=settings.PUBLIC_API_URL or "",
        mqtt_uri=_resolve_public_mqtt_uri(),
        mqtt_username=settings.MQTT_USERNAME or "",
        mqtt_password=settings.MQTT_PASSWORD or "",
        device_token=resolved_token,
        paired=paired,
        pairing_code=pairing_code,
        mode=device.mode.value,
        user=paired_user_info,
        firmware=DeviceBootstrapFirmware(
            version=latest_ver,
            url=settings.LATEST_FIRMWARE_URL or "",
            update_available=update_available,
        ),
    )


@router.post("/code/generate", response_model=DeviceCodeResponse)
async def generate_pairing_code_for_device(
    data: DeviceRequestCode,
    session: AsyncSession = Depends(get_session),
):
    """IoT Console calls this endpoint (or MQTT triggers it) to generate an unclaimed 6-digit code.
    Displayed on TFT LCD screen for student to link via Web or Orbit desktop."""
    device = (await session.execute(
        select(Device).where(Device.device_id == data.device_id)
    )).scalar_one_or_none()

    now = datetime.now(timezone.utc)

    if not device:
        device = Device(
            device_id=data.device_id,
            name=f"Konsol {data.device_id}",
            status=DeviceStatus.UNPAIRED,
            mode=DeviceMode.LEARNING,
        )
        session.add(device)
        await session.flush()
        await session.refresh(device)

    # Generate unique 6-digit code
    code = _generate_pairing_code()
    expires_at = now + timedelta(seconds=PAIRING_TTL_SECONDS * 2)  # 10 minutes

    UNCLAIMED_PAIRING_CODES[code] = {
        "device_id": device.device_id,
        "id": device.id,
        "expires_at": expires_at,
    }

    # Notify console via MQTT to show code on LCD
    await mqtt_service.publish(device.device_id, "pair", {
        "code": code,
        "expires_in": PAIRING_TTL_SECONDS * 2,
    })

    return DeviceCodeResponse(
        device_id=device.device_id,
        code=code,
        expires_in_seconds=PAIRING_TTL_SECONDS * 2,
    )


@router.post("/code/link", response_model=dict)
async def link_device_by_code(
    data: LinkByCodeRequest,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    """Student enters the 6-digit code displayed on IoT console into Website or Orbit desktop.
    Instantly links the console to student's account."""
    code = data.code.strip()
    now = datetime.now(timezone.utc)

    target_device_id_str: str | None = None
    target_device_db_id: int | None = None

    # 1. Check unclaimed memory codes
    if code in UNCLAIMED_PAIRING_CODES:
        entry = UNCLAIMED_PAIRING_CODES[code]
        if entry["expires_at"] > now:
            target_device_id_str = entry["device_id"]
            target_device_db_id = entry["id"]
        else:
            del UNCLAIMED_PAIRING_CODES[code]

    # 2. Check pending DB pairings
    if not target_device_db_id:
        pending_db = (await session.execute(
            select(DevicePairing)
            .where(
                DevicePairing.pairing_code == code,
                DevicePairing.is_active.is_(False),
                DevicePairing.unpaired_at.is_(None),
                DevicePairing.expires_at > now,
            )
            .order_by(DevicePairing.id.desc())
            .limit(1)
        )).scalar_one_or_none()

        if pending_db:
            target_device_db_id = pending_db.device_id

    if not target_device_db_id and not target_device_id_str:
        raise HTTPException(
            status_code=400,
            detail="Kode penautan tidak valid atau telah kedaluwarsa. Periksa layar konsol untuk kode baru."
        )

    # Fetch device
    if target_device_db_id:
        device = (await session.execute(
            select(Device).where(Device.id == target_device_db_id).with_for_update()
        )).scalar_one_or_none()
    else:
        device = (await session.execute(
            select(Device).where(Device.device_id == target_device_id_str).with_for_update()
        )).scalar_one_or_none()

    if not device:
        raise HTTPException(status_code=404, detail="Perangkat konsol tidak ditemukan")

    # Deactivate older pairings for this device
    old_pairings = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.is_active.is_(True),
        )
    )).scalars().all()
    for op in old_pairings:
        op.is_active = False
        op.unpaired_at = now

    # Create new active pairing for current student
    new_pairing = DevicePairing(
        device_id=device.id,
        user_id=current_user.id,
        pairing_code=code,
        is_active=True,
        paired_at=now,
    )
    device.status = DeviceStatus.ONLINE
    session.add(new_pairing)
    session.add(device)
    await session.flush()
    await session.refresh(device)

    # Clean up unclaimed cache
    if code in UNCLAIMED_PAIRING_CODES:
        del UNCLAIMED_PAIRING_CODES[code]

    # Notify physical console via MQTT
    await mqtt_service.publish(device.device_id, "pair_success", {
        "user_id": current_user.id,
        "user_name": current_user.name,
    })
    await mqtt_service.publish(device.device_id, "speak", {
        "text": f"Konsol berhasil ditautkan ke akun {current_user.name}!"
    })

    return {
        "success": True,
        "message": f"Konsol {device.name} ({device.device_id}) berhasil ditautkan!",
        "device": _device_response(device).model_dump(mode="json"),
    }


# ——— Commands ———


@router.post("/{device_identifier}/commands", response_model=DeviceCommandResponse, status_code=201)
async def send_device_command(
    device_identifier: str,
    data: DeviceCommandRequest,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = await _get_owned_device(session, device_identifier, current_user.id)

    if not device.is_active:
        raise HTTPException(status_code=400, detail="Device is inactive")

    cmd = DeviceCommand(
        device_id=device.id,
        command=data.command.value,
        payload=data.payload,
        status="pending",
    )
    session.add(cmd)
    await session.flush()

    # Publish to MQTT
    success = await mqtt_service.publish(
        device.device_id,
        data.command.value,
        data.payload,
        command_id=cmd.id,
    )

    cmd.status = "sent" if success else "failed"
    session.add(cmd)
    await session.flush()
    await session.refresh(cmd)

    return DeviceCommandResponse(
        id=cmd.id,
        device_id=cmd.device_id,
        command=cmd.command,
        payload=cmd.payload,
        status=cmd.status,
        created_at=cmd.created_at,
    )


@router.get("/{device_identifier}/commands", response_model=list[DeviceCommandResponse])
async def list_device_commands(
    device_identifier: str,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = await _get_owned_device(session, device_identifier, current_user.id)

    cmds = (await session.execute(
        select(DeviceCommand)
        .where(DeviceCommand.device_id == device.id)
        .order_by(DeviceCommand.created_at.desc())
        .limit(50)
    )).scalars().all()

    return [
        DeviceCommandResponse(
            id=c.id,
            device_id=c.device_id,
            command=c.command,
            payload=c.payload,
            status=c.status,
            response=c.response,
            created_at=c.created_at,
            completed_at=c.completed_at,
        )
        for c in cmds
    ]


@router.get("/firmware/latest")
async def get_latest_firmware():
    """Return latest available ESP32-S3 OTA firmware metadata."""
    import json
    from pathlib import Path
    from app.core.config import settings

    fw_dir = Path("/app/static/firmware") if Path("/app/static/firmware").exists() else Path("static/firmware")
    manifest = fw_dir / "latest.json"
    public_base = (settings.PUBLIC_API_URL or "https://nara.my.id").rstrip("/")

    if manifest.exists():
        try:
            data = json.loads(manifest.read_text(encoding="utf-8"))
            if "download_url" not in data and data.get("filename"):
                data["download_url"] = f"{public_base}/static/firmware/{data['filename']}"
            return data
        except Exception:
            pass

    return {
        "version": "0.1.0",
        "filename": "nara-esp32.bin",
        "download_url": f"{public_base}/static/firmware/nara-esp32.bin",
        "sha256": "",
        "changelog": "Baseline firmware v0.1.0 (ILI9488 + Voice AI + Captive Portal NVS)",
        "available": (fw_dir / "nara-esp32.bin").exists(),
    }


@router.post("/{device_identifier}/ota", response_model=DeviceCommandResponse)
async def trigger_device_ota(
    device_identifier: str,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    """Trigger Over-The-Air (OTA) firmware update command to an owned NARA console via MQTT."""
    device = await _get_owned_device(session, device_identifier, current_user.id)
    fw = await get_latest_firmware()

    payload = {
        "version": fw.get("version", "0.1.0"),
        "url": fw.get("download_url", ""),
        "sha256": fw.get("sha256", ""),
    }

    cmd = DeviceCommand(
        device_id=device.id,
        command="ota_update",
        payload=payload,
        status="pending",
    )
    session.add(cmd)
    await session.flush()
    await session.refresh(cmd)

    success = await mqtt_service.publish(
        device.device_id,
        "ota_update",
        payload,
        command_id=cmd.id,
    )
    cmd.status = "sent" if success else "failed"
    session.add(cmd)
    await session.flush()
    await session.refresh(cmd)

    return DeviceCommandResponse(
        id=cmd.id,
        device_id=cmd.device_id,
        command=cmd.command,
        payload=cmd.payload,
        status=cmd.status,
        created_at=cmd.created_at,
    )


class CompanionReactRequest(BaseModel):
    event_type: str
    detail: str | None = None
    topic: str | None = None
    combo: int | None = None
    text: str | None = None
    force: bool = False


@router.post("/companion/react")
async def companion_react(
    body: CompanionReactRequest,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    """Trigger spoken IoT companion feedback from any connected NARA client."""
    from app.devices.companion import build_reaction_text, speak_to_user_devices

    spoken = build_reaction_text(
        body.event_type,
        user_name=current_user.name,
        detail=body.detail,
        topic=body.topic,
        combo=body.combo,
        custom_text=body.text,
    )
    sent = await speak_to_user_devices(
        session,
        current_user.id,
        spoken,
        force=body.force,
    )
    return {"sent_devices": sent, "spoken_text": spoken}


