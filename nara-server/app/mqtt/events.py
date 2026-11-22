"""MQTT device event handlers — update DB on device status/sensor/response."""
from datetime import datetime, timezone
import json

from sqlalchemy import select
from sqlalchemy.ext.asyncio import AsyncSession

from app.core.database import AsyncSessionLocal
from app.devices.models import Device, DeviceStatus, DeviceMode, DeviceCommand, DevicePairing
from app.devices.auth import is_device_authenticated
from app.mqtt.client import mqtt_service
from app.websocket.manager import ws_manager
from app.core.logging import get_logger

logger = get_logger(__name__)


async def _get_device_owner(device_id: str, session: AsyncSession) -> int | None:
    """Resolve the user who owns/paired this device via DevicePairing."""
    result = await session.execute(
        select(DevicePairing.user_id)
        .join(Device, Device.id == DevicePairing.device_id)
        .where(Device.device_id == device_id, DevicePairing.is_active == True)  # noqa: E712
    )
    return result.scalar()


async def handle_device_status(device_id: str, payload: dict):
    if not is_device_authenticated(device_id, payload.get("device_token")):
        logger.warning("Rejected unauthenticated device status", device_id=device_id)
        return
    async with AsyncSessionLocal() as session:
        result = await session.execute(
            select(Device).where(Device.device_id == device_id)
        )
        device = result.scalar_one_or_none()

        if not device:
            # First status packet is the device's discovery/registration event.
            device = Device(
                device_id=device_id,
                name=device_id,
                status=DeviceStatus.UNPAIRED,
                firmware_version=payload.get("firmware"),
            )
            session.add(device)
            await session.flush()

        new_status = payload.get("status", "online")
        try:
            device.status = DeviceStatus(new_status)
        except ValueError:
            logger.warning("Invalid device status", device_id=device_id, status=new_status)
            return
        device.last_seen = datetime.now(timezone.utc)

        if "ip" in payload:
            device.ip_address = payload["ip"]
        if "firmware" in payload:
            device.firmware_version = payload["firmware"]
        if "mode" in payload:
            try:
                device.mode = DeviceMode(payload["mode"])
            except (TypeError, ValueError):
                logger.warning("Invalid device mode", device_id=device_id, mode=payload["mode"])
                return

        session.add(device)
        await session.commit()

        # Notify device owner via WebSocket
        owner_id = await _get_device_owner(device_id, session)
        if owner_id:
            await ws_manager.send_to_user(
                owner_id,
                ws_manager.EVENT_DEVICE_STATUS,
                {
                    "device_id": device_id,
                    "status": new_status,
                    "mode": device.mode,
                    "firmware": device.firmware_version,
                },
            )

        logger.info("Device status updated", device_id=device_id, status=new_status)


async def handle_device_response(device_id: str, payload: dict):
    if not is_device_authenticated(device_id, payload.get("device_token")):
        logger.warning("Rejected unauthenticated device response", device_id=device_id)
        return
    async with AsyncSessionLocal() as session:
        cmd_id = payload.get("command_id")
        if not cmd_id:
            return

        result = await session.execute(
            select(DeviceCommand)
            .join(Device, Device.id == DeviceCommand.device_id)
            .where(
                DeviceCommand.id == cmd_id,
                Device.device_id == device_id,
            )
        )
        cmd = result.scalar_one_or_none()

        if cmd:
            cmd.status = "delivered"
            cmd.response = payload.get("data")
            cmd.completed_at = datetime.now(timezone.utc)
            session.add(cmd)
            await session.commit()

            owner_id = await _get_device_owner(device_id, session)
            if owner_id:
                await ws_manager.send_to_user(
                    owner_id,
                    "device_command_done",
                    {
                        "device_id": device_id,
                        "command_id": cmd_id,
                        "response": cmd.response,
                    },
                )

            logger.info("Device command response", device_id=device_id, command_id=cmd_id)


async def handle_device_sensor(device_id: str, payload: dict):
    if not is_device_authenticated(device_id, payload.get("device_token")):
        logger.warning("Rejected unauthenticated device sensor", device_id=device_id)
        return
    async with AsyncSessionLocal() as session:
        owner_id = await _get_device_owner(device_id, session)

    if owner_id:
        await ws_manager.send_to_user(
            owner_id,
            ws_manager.EVENT_DEVICE_SENSOR,
            {"device_id": device_id, "data": payload},
        )

    logger.info("Sensor data received", device_id=device_id, data=payload)


def register_events():
    mqtt_service.register_handler("device/status", handle_device_status)
    mqtt_service.register_handler("device/response", handle_device_response)
    mqtt_service.register_handler("device/sensor", handle_device_sensor)
    logger.info("MQTT device event handlers registered")
