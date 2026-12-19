"""Device voice endpoint — VOICE_WITH_AI mode.

The ESP32 posts base64 WAV audio here over HTTP (audio is too large to
comfortably move through MQTT). The server runs the STT → AI → TTS pipeline
and returns the reply text plus a base64 16 kHz PCM WAV response the device
can play directly via its I2S speaker.

The device authenticates with a per-device token in the
``X-NARA-Device-Token`` header; user JWT is not required.
"""
import base64
import binascii
import os
import tempfile

from fastapi import APIRouter, Depends, Header, HTTPException
from pydantic import BaseModel
from sqlalchemy import select
from sqlalchemy.ext.asyncio import AsyncSession

from app.core.database import get_session
from app.ai.voice_handler import process_voice_input
from app.ai.provider import generate_speech, transcribe_audio, vision_chat
from app.core.logging import get_logger
from app.devices.auth import require_device_token
from app.devices.learn import _resolve_device_level
from app.devices.models import Device, DevicePairing

logger = get_logger(__name__)

router = APIRouter(prefix="/api/v1/devices", tags=["devices-voice"])


class VoiceInput(BaseModel):
    device_id: str
    audio: str  # base64 WAV (16 kHz mono 16-bit recommended)
    education_level: str | None = None
    subject: str | None = "informatika"


class VoiceOutput(BaseModel):
    text: str
    reply: str
    audio: str = ""  # base64 PCM WAV (16 kHz mono 16-bit), empty if TTS failed
    sample_rate: int = 16000


class VisionInput(VoiceInput):
    image: str  # base64 JPEG
    vision_mode: str | None = "general"  # "soal" | "komponen" | "general"


_VISION_MODE_PROMPTS = {
    "soal": (
        "Siswa memotret sebuah soal pelajaran. Baca soal pada gambar, lalu bimbing "
        "cara mengerjakannya langkah demi langkah secara singkat dan jelas (maksimal 4 kalimat) "
        "agar siswa paham konsepnya."
    ),
    "komponen": (
        "Siswa memotret komponen atau rangkaian elektronik. Identifikasi nama komponen yang terlihat "
        "(misal resistor, sensor, ESP32, LED, kabel), jelaskan fungsinya, dan beri 1 tips pemasangan aman."
    ),
}


@router.post("/voice", response_model=VoiceOutput)
async def device_voice(
    data: VoiceInput,
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    require_device_token(data.device_id, x_nara_device_token)
    if not data.audio:
        raise HTTPException(status_code=400, detail="Missing audio payload")

    level = data.education_level
    if not level:
        level = await _resolve_device_level(session, data.device_id)

    owner_id = (await session.execute(
        select(DevicePairing.user_id)
        .join(Device, Device.id == DevicePairing.device_id)
        .where(Device.device_id == data.device_id, DevicePairing.is_active.is_(True))
        .limit(1)
    )).scalar_one_or_none()

    try:
        result = await process_voice_input(
            device_id=data.device_id,
            audio_base64=data.audio,
            education_level=level or "SD",
            subject=data.subject or "informatika",
            owner_id=owner_id,
        )
    except Exception as e:
        logger.error("Voice pipeline error", device_id=data.device_id, error=str(e))
        raise HTTPException(status_code=502, detail="Voice processing failed")

    return VoiceOutput(
        text=result.get("text", ""),
        reply=result.get("reply", ""),
        audio=result.get("audio_base64", ""),
    )


@router.post("/vision", response_model=VoiceOutput)
async def device_vision(
    data: VisionInput,
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    require_device_token(data.device_id, x_nara_device_token)
    if not data.audio or not data.image:
        raise HTTPException(status_code=400, detail="Missing audio or image payload")
    try:
        audio_bytes = base64.b64decode(data.audio, validate=True)
        image_bytes = base64.b64decode(data.image, validate=True)
    except (ValueError, binascii.Error) as exc:
        raise HTTPException(status_code=400, detail="Invalid base64 payload") from exc
    if len(audio_bytes) > 2_000_000 or len(image_bytes) > 1_500_000:
        raise HTTPException(status_code=413, detail="Vision payload too large")

    level = data.education_level or await _resolve_device_level(session, data.device_id)
    vmode = (data.vision_mode or "general").lower()
    mode_hint = _VISION_MODE_PROMPTS.get(vmode, "")

    with tempfile.NamedTemporaryFile(delete=False, suffix=".wav") as tmp:
        tmp.write(audio_bytes)
        audio_path = tmp.name
    try:
        text = await transcribe_audio(audio_path, language="id")
        user_q = text or (
            "Bantu saya mengerjakan soal pada foto ini." if vmode == "soal"
            else "Kenali komponen elektronik pada foto ini." if vmode == "komponen"
            else "Jelaskan benda pada gambar ini."
        )
        prompt = f"{mode_hint}\nPertanyaan siswa: {user_q}".strip() if mode_hint else user_q
        reply = await vision_chat(
            prompt,
            data.image,
            level or "SD",
            data.subject or "informatika",
        )
    except Exception as exc:
        logger.error("Vision pipeline error", device_id=data.device_id, error=str(exc))
        raise HTTPException(status_code=502, detail="Vision processing failed") from exc
    finally:
        os.unlink(audio_path)

    try:
        wav = await generate_speech(reply, voice="bella", as_pcm=True)
        audio = base64.b64encode(wav).decode("ascii")
    except Exception as exc:
        logger.error("Vision TTS failed", device_id=data.device_id, error=str(exc))
        audio = ""

    return VoiceOutput(
        text=text,
        reply=reply,
        audio=audio,
    )
