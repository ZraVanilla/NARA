"""Device voice endpoint — VOICE_WITH_AI mode.

The ESP32 posts base64 WAV audio here over HTTP (audio is too large to
comfortably move through MQTT). The server runs the STT → AI → TTS pipeline
and returns the reply text plus a base64 16 kHz PCM WAV response the device
can play directly via its I2S speaker.

No user JWT is required: the device is identified by its device_id so it can
be used before the user finishes pairing.
"""
from fastapi import APIRouter, HTTPException
from pydantic import BaseModel

from app.ai.voice_handler import process_voice_input
from app.core.logging import get_logger

logger = get_logger(__name__)

router = APIRouter(prefix="/api/v1/devices", tags=["devices-voice"])


class VoiceInput(BaseModel):
    device_id: str
    audio: str  # base64 WAV (16 kHz mono 16-bit recommended)
    education_level: str | None = "SD"
    subject: str | None = "informatika"


class VoiceOutput(BaseModel):
    text: str
    reply: str
    audio: str = ""  # base64 PCM WAV (16 kHz mono 16-bit), empty if TTS failed
    sample_rate: int = 16000


@router.post("/voice", response_model=VoiceOutput)
async def device_voice(data: VoiceInput):
    if not data.audio:
        raise HTTPException(status_code=400, detail="Missing audio payload")

    try:
        result = await process_voice_input(
            device_id=data.device_id,
            audio_base64=data.audio,
            education_level=data.education_level or "SD",
            subject=data.subject or "informatika",
        )
    except Exception as e:
        logger.error("Voice pipeline error", device_id=data.device_id, error=str(e))
        raise HTTPException(status_code=502, detail="Voice processing failed")

    return VoiceOutput(
        text=result.get("text", ""),
        reply=result.get("reply", ""),
        audio=result.get("audio_base64", ""),
    )