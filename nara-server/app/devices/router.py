import random
import string
from datetime import datetime, timezone

from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func, and_

from app.core.database import get_session
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.devices.models import Device, DeviceStatus, DeviceMode, DevicePairing, DeviceCommand
from app.devices.schemas import (
    DeviceCreate, DeviceUpdate, DeviceResponse, DeviceListResponse,
    PairingResponse, PairingConfirm,
    DeviceCommandRequest, DeviceCommandResponse,
)
from app.mqtt.client import mqtt_service

router = APIRouter(prefix="/api/v1/devices", tags=["devices"])


def _generate_pairing_code() -> str:
    return "".join(random.choices(string.digits, k=6))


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
    # Devices paired to the current user (active pairing).
    paired_rows = (await session.execute(
        select(Device)
        .join(
            DevicePairing,
            and_(DevicePairing.device_id == Device.id, DevicePairing.is_active == True),
        )
        .where(DevicePairing.user_id == current_user.id)
        .order_by(Device.created_at.desc())
    )).scalars().all()

    # Devices with no active pairing at all — visible so they can be paired.
    paired_ids_subq = select(DevicePairing.device_id).where(DevicePairing.is_active == True)
    unpaired_rows = (await session.execute(
        select(Device)
        .where(~Device.id.in_(paired_ids_subq))
        .order_by(Device.created_at.desc())
    )).scalars().all()

    paired_id_set = {d.id for d in paired_rows}
    items = []
    seen = set()
    for d in list(paired_rows) + list(unpaired_rows):
        if d.id in seen:
            continue
        seen.add(d.id)
        if status and d.status.value != status:
            continue
        items.append(DeviceResponse(
            id=d.id,
            device_id=d.device_id,
            name=d.name,
            status=d.status.value,
            mode=d.mode.value,
            firmware_version=d.firmware_version,
            ip_address=d.ip_address,
            last_seen=d.last_seen,
            is_active=d.is_active,
            is_paired=d.id in paired_id_set,
            created_at=d.created_at,
        ))

    return DeviceListResponse(total=len(items), items=items)


@router.get("/{device_id_int}", response_model=DeviceResponse)
async def get_device(
    device_id_int: int,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = (await session.execute(
        select(Device).where(Device.id == device_id_int)
    )).scalar_one_or_none()

    if not device:
        raise HTTPException(status_code=404, detail="Device not found")

    pairing = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.is_active == True,
        )
    )).scalar_one_or_none()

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
        is_paired=pairing is not None,
        created_at=device.created_at,
    )


@router.patch("/{device_id_int}", response_model=DeviceResponse)
async def update_device(
    device_id_int: int,
    data: DeviceUpdate,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = (await session.execute(
        select(Device).where(Device.id == device_id_int)
    )).scalar_one_or_none()

    if not device:
        raise HTTPException(status_code=404, detail="Device not found")

    if data.name is not None:
        device.name = data.name
    if data.mode is not None:
        device.mode = DeviceMode(data.mode)
    if data.is_active is not None:
        device.is_active = data.is_active

    session.add(device)
    await session.flush()
    await session.refresh(device)

    pairing = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.is_active == True,
        )
    )).scalar_one_or_none()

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
        is_paired=pairing is not None,
        created_at=device.created_at,
    )


# ——— Pairing ———


@router.post("/{device_id_int}/pair", response_model=PairingResponse)
async def initiate_pairing(
    device_id_int: int,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = (await session.execute(
        select(Device).where(Device.id == device_id_int)
    )).scalar_one_or_none()

    if not device:
        raise HTTPException(status_code=404, detail="Device not found")

    # Deactivate old pairings
    old = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device.id,
            DevicePairing.is_active == True,
        )
    )).scalars().all()

    for o in old:
        o.is_active = False
        o.unpaired_at = datetime.now(timezone.utc)
        session.add(o)

    code = _generate_pairing_code()
    pairing = DevicePairing(
        device_id=device.id,
        user_id=current_user.id,
        pairing_code=code,
    )
    session.add(pairing)

    device.status = DeviceStatus.PAIRED
    session.add(device)
    await session.flush()

    # Send pairing code to device via MQTT
    await mqtt_service.publish(device.device_id, "pair", {"code": code})

    return PairingResponse(
        device_id=device.id,
        pairing_code=code,
        expires_in_seconds=300,
    )


@router.post("/{device_id_int}/pair/confirm")
async def confirm_pairing(
    device_id_int: int,
    data: PairingConfirm,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    pairing = (await session.execute(
        select(DevicePairing).where(
            DevicePairing.device_id == device_id_int,
            DevicePairing.user_id == current_user.id,
            DevicePairing.pairing_code == data.pairing_code,
            DevicePairing.is_active == True,
        )
    )).scalar_one_or_none()

    if not pairing:
        raise HTTPException(status_code=400, detail="Invalid or expired pairing code")

    device = (await session.execute(
        select(Device).where(Device.id == device_id_int)
    )).scalar_one()

    device.status = DeviceStatus.ONLINE
    session.add(device)
    await session.flush()

    return {"status": "ok", "message": f"Device {device.name} paired successfully"}


# ——— Commands ———


@router.post("/{device_id_int}/commands", response_model=DeviceCommandResponse, status_code=201)
async def send_device_command(
    device_id_int: int,
    data: DeviceCommandRequest,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = (await session.execute(
        select(Device).where(Device.id == device_id_int)
    )).scalar_one_or_none()

    if not device:
        raise HTTPException(status_code=404, detail="Device not found")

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


@router.get("/{device_id_int}/commands", response_model=list[DeviceCommandResponse])
async def list_device_commands(
    device_id_int: int,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    device = (await session.execute(
        select(Device).where(Device.id == device_id_int)
    )).scalar_one_or_none()

    if not device:
        raise HTTPException(status_code=404, detail="Device not found")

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
