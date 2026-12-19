"""MQTT handlers for VOICE_WITH_AI device mode.

Topics:
  nara/device/{id}/voice       – audio input from device
  nara/device/{id}/voice_start – device enters voice mode
  nara/device/{id}/voice_end   – device exits voice mode

Response goes via mqtt_service.publish as command: voice_response / voice_status.
"""
import json

from sqlalchemy import select

from app.core.database import AsyncSessionLocal
from app.devices.models import Device, DevicePairing
from app.devices.auth import is_device_authenticated
from app.mqtt.client import mqtt_service
from app.ai.voice_handler import process_voice_input, end_voice_session
from app.core.logging import get_logger

logger = get_logger(__name__)


async def _get_owner_id(device_id: str) -> int | None:
    async with AsyncSessionLocal() as session:
        result = await session.execute(
            select(DevicePairing.user_id)
            .join(Device, Device.id == DevicePairing.device_id)
            .where(Device.device_id == device_id, DevicePairing.is_active == True)  # noqa: E712
        )
        return result.scalar()


async def handle_voice_input(device_id: str, payload: dict):
    if not is_device_authenticated(device_id, payload.get("device_token")):
        logger.warning("Rejected unauthenticated voice input", device_id=device_id)
        return
    audio_b64 = payload.get("audio")
    if not audio_b64:
        logger.warning("Voice payload missing audio", device_id=device_id)
        return

    education_level = payload.get("education_level", "SD")
    subject = payload.get("subject", "informatika")
    owner_id = await _get_owner_id(device_id)

    try:
        result = await process_voice_input(
            device_id=device_id,
            audio_base64=audio_b64,
            education_level=education_level,
            subject=subject,
            owner_id=owner_id,
        )

        await mqtt_service.publish(
            device_id,
            "voice_response",
            {
                "text": result["text"],
                "reply": result["reply"],
                "audio": result["audio_base64"],
                "conversation_id": result.get("conversation_id"),
            },
        )

        logger.info(
            "Voice response sent",
            device_id=device_id,
            reply_preview=result["reply"][:60] if result["reply"] else "",
            has_audio=bool(result["audio_base64"]),
        )

    except Exception as e:
        logger.error("Voice pipeline error", device_id=device_id, error=str(e))
        await mqtt_service.publish(
            device_id, "voice_error", {"error": "Voice processing failed"},
        )


async def handle_voice_start(device_id: str, payload: dict):
    if not is_device_authenticated(device_id, payload.get("device_token")):
        logger.warning("Rejected unauthenticated voice start", device_id=device_id)
        return
    logger.info("Voice session started", device_id=device_id)
    await mqtt_service.publish(
        device_id, "voice_status", {"status": "ready", "message": "Voice mode active"},
    )


async def handle_voice_end(device_id: str, payload: dict):
    if not is_device_authenticated(device_id, payload.get("device_token")):
        logger.warning("Rejected unauthenticated voice end", device_id=device_id)
        return
    end_voice_session(device_id)
    logger.info("Voice session ended", device_id=device_id)
    await mqtt_service.publish(
        device_id, "voice_status", {"status": "stopped"},
    )


def register_voice_events():
    mqtt_service.register_handler("device/voice", handle_voice_input)
    mqtt_service.register_handler("device/voice_start", handle_voice_start)
    mqtt_service.register_handler("device/voice_end", handle_voice_end)
    logger.info("Voice AI MQTT handlers registered")
