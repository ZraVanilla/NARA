"""End-to-end voice pipeline: audio → STT → AI Chat → TTS → audio.

Used by the VOICE_WITH_AI device mode (via MQTT or the device HTTP endpoint).
"""
import base64
import tempfile
import os

from sqlalchemy import select

from app.core.database import AsyncSessionLocal
from app.ai.models import AIConversation, AIMessage
from app.ai.provider import (
    NARA_VOICE_COMPANION_ADDON,
    chat,
    transcribe_audio,
    generate_speech,
)
from app.auth.models import User
from app.education.models import Material, UserProgress
from app.core.logging import get_logger

logger = get_logger(__name__)

_voice_sessions: dict[str, int] = {}
_inmemory_history: dict[str, list[dict]] = {}


async def _build_companion_context(owner_id: int | None) -> str:
    parts = [NARA_VOICE_COMPANION_ADDON.strip()]
    if not owner_id:
        return "\n".join(parts)
    try:
        async with AsyncSessionLocal() as session:
            user = (await session.execute(
                select(User).where(User.id == owner_id)
            )).scalar_one_or_none()
            if user and user.name:
                first_name = user.name.strip().split()[0]
                parts.append(f"Nama panggilan siswa: {first_name}")
            recent_titles = (await session.execute(
                select(Material.title)
                .join(UserProgress, UserProgress.material_id == Material.id)
                .where(UserProgress.user_id == owner_id)
                .order_by(UserProgress.updated_at.desc())
                .limit(2)
            )).scalars().all()
            if recent_titles:
                parts.append(f"Materi terakhir yang sedang dipelajari siswa: {', '.join(recent_titles)}")
    except Exception as exc:
        logger.warning("Failed to build voice companion context", error=str(exc))
    return "\n".join(parts)


async def process_voice_input(
    device_id: str,
    audio_base64: str,
    education_level: str = "SD",
    subject: str = "informatika",
    owner_id: int | None = None,
) -> dict:
    """Full voice pipeline: audio → STT → chat → TTS.

    Returns dict with keys: text, reply, audio_base64, conversation_id.
    """
    audio_bytes = base64.b64decode(audio_base64)

    with tempfile.NamedTemporaryFile(delete=False, suffix=".wav") as tmp:
        tmp.write(audio_bytes)
        tmp_path = tmp.name

    try:
        text = await transcribe_audio(tmp_path, language="id")
        logger.info("Voice STT result", device_id=device_id, text_preview=text[:80])
    finally:
        os.unlink(tmp_path)

    if not text.strip():
        return {
            "text": "", "reply": "Maaf, saya tidak menangkap suara kamu. Coba lagi ya.",
            "audio_base64": "", "conversation_id": None,
        }

    messages = await _load_history(device_id, text, owner_id, education_level, subject)
    companion_context = await _build_companion_context(owner_id)

    try:
        reply = await chat(
            messages=messages,
            education_level=education_level,
            subject=subject,
            extra_system_context=companion_context,
        )
    except Exception as e:
        logger.error("AI chat failed in voice pipeline", error=str(e))
        return {
            "text": text,
            "reply": "Maaf, ada gangguan di server AI. Coba lagi nanti ya.",
            "audio_base64": "", "conversation_id": None,
        }

    await _save_history(device_id, owner_id, text, reply)

    try:
        audio_out = await generate_speech(reply, voice="bella", as_pcm=True)
        audio_out_b64 = base64.b64encode(audio_out).decode("ascii")
    except Exception as e:
        logger.error("TTS failed", error=str(e))
        audio_out_b64 = ""

    return {
        "text": text, "reply": reply,
        "audio_base64": audio_out_b64, "conversation_id": _voice_sessions.get(device_id),
    }


async def _load_history(
    device_id: str, text: str, owner_id: int | None,
    education_level: str, subject: str,
) -> list[dict]:
    """Return chat history (last 15 messages) plus the new user message.

    Paired devices persist history in PostgreSQL. Unpaired devices keep a
    small in-memory history so the voice demo works before pairing.
    """
    if owner_id:
        conv_id = await _get_or_create_voice_conversation(
            device_id, owner_id, education_level, subject
        )
        async with AsyncSessionLocal() as session:
            history = (await session.execute(
                select(AIMessage)
                .where(AIMessage.conversation_id == conv_id)
                .order_by(AIMessage.created_at.asc())
                .limit(15)
            )).scalars().all()
        return [{"role": m.role, "content": m.content} for m in history] + \
            [{"role": "user", "content": text}]

    history = _inmemory_history.get(device_id, [])
    history = (history + [{"role": "user", "content": text}])[-15:]
    return history


async def _save_history(device_id: str, owner_id: int | None, text: str, reply: str):
    if owner_id:
        conv_id = _voice_sessions.get(device_id)
        if not conv_id:
            return
        async with AsyncSessionLocal() as session:
            from sqlalchemy import func
            session.add(AIMessage(conversation_id=conv_id, role="user", content=text))
            session.add(AIMessage(conversation_id=conv_id, role="assistant", content=reply))
            result = await session.execute(
                select(AIConversation).where(AIConversation.id == conv_id)
            )
            conv = result.scalar_one_or_none()
            if conv:
                conv.updated_at = func.now()
                session.add(conv)
            await session.commit()
        return

    history = _inmemory_history.get(device_id, [])
    history += [{"role": "user", "content": text}, {"role": "assistant", "content": reply}]
    _inmemory_history[device_id] = history[-30:]


async def _get_or_create_voice_conversation(
    device_id: str, owner_id: int,
    education_level: str, subject: str,
) -> int:
    existing = _voice_sessions.get(device_id)
    if existing:
        async with AsyncSessionLocal() as session:
            result = await session.execute(
                select(AIConversation).where(
                    AIConversation.id == existing,
                    AIConversation.user_id == owner_id,
                )
            )
            if result.scalar_one_or_none():
                return existing

    async with AsyncSessionLocal() as session:
        conv = AIConversation(
            user_id=owner_id,
            title=f"Voice Chat - {subject} {education_level}",
            education_level=education_level,
            subject=subject,
        )
        session.add(conv)
        await session.commit()
        await session.refresh(conv)
        _voice_sessions[device_id] = conv.id
        return conv.id


def end_voice_session(device_id: str):
    _voice_sessions.pop(device_id, None)