"""Unified IoT Companion Reaction Engine.

Every connected NARA software client (Website, Mobile, Desktop, VS Code) or
backend endpoint can trigger spoken feedback on the student's paired ESP32-S3
console through this single module.
"""
from __future__ import annotations

import re
import time

from sqlalchemy import select
from sqlalchemy.ext.asyncio import AsyncSession

from app.core.logging import get_logger
from app.devices.models import Device, DevicePairing, DeviceStatus
from app.mqtt.client import mqtt_service

logger = get_logger(__name__)

# Per-user cooldown to prevent flooding the ESP32 speaker on rapid clicks
_last_spoken_at: dict[int, float] = {}


def clean_speech_text(text: str, max_chars: int = 340) -> str:
    cleaned = re.sub(r"[#*`_~>\[\]]+", " ", text or "")
    cleaned = re.sub(r"\s+", " ", cleaned).strip()
    if len(cleaned) <= max_chars:
        return cleaned
    cut = cleaned[:max_chars].rsplit(" ", 1)[0]
    return (cut or cleaned[:max_chars]).rstrip(",;:") + "."


def build_reaction_text(
    event_type: str,
    *,
    user_name: str | None = None,
    detail: str | None = None,
    topic: str | None = None,
    combo: int | None = None,
    custom_text: str | None = None,
) -> str:
    """Build natural Indonesian companion speech for any software event."""
    if custom_text and custom_text.strip():
        return clean_speech_text(custom_text)

    first = (user_name or "").strip().split()[0] if user_name else ""
    nama = f" {first}" if first else ""
    det = clean_speech_text(detail or "", max_chars=220)
    top = clean_speech_text(topic or "", max_chars=80)

    if event_type == "login_greeting":
        return f"Halo{nama}! Selamat datang kembali di NARA. Yuk mulai belajar bareng hari ini!"
    if event_type == "material_completed":
        if top:
            return f"Keren{nama}! Kamu baru saja menyelesaikan materi {top}. Dapat 25 XP tambahan!"
        return f"Keren{nama}! Materi selesai dipelajari, dapat 25 XP tambahan!"
    if event_type == "study_wrong":
        if det:
            return f"Ups{nama}, jawabanmu kurang tepat nih! {det}"
        return f"Ups{nama}, jawabanmu masih kurang tepat. Yuk perhatikan lagi dan coba kartu berikutnya!"
    if event_type == "study_correct":
        if combo and combo >= 2:
            return f"Mantap{nama}! Jawabanmu benar, combo {combo} berturut-turut!"
        return f"Betul banget{nama}! Lanjutkan ya!"
    if event_type == "flashcard_done":
        if top:
            return f"Hebat{nama}! Semua kartu flashcard materi {top} sudah kamu pahami!"
        return f"Hebat{nama}! Semua kartu flashcard sudah kamu pahami!"
    if event_type == "sandbox_error":
        if det:
            return f"Eh{nama}, kode kamu ada error nih: {det}. Coba periksa lagi atau tanya AI Code Doctor ya!"
        return f"Eh{nama}, kode kamu masih error. Coba cek tanda kurung atau nama variabelnya ya!"
    if event_type == "sandbox_ok":
        return f"Sip{nama}! Kode kamu berhasil dijalankan tanpa error. Keren!"
    if event_type == "ai_reply":
        return det or f"Halo{nama}, aku sudah menyiapkan jawaban di layar kamu."

    return det or f"Halo{nama}, semangat belajarnya ya!"


async def speak_to_user_devices(
    session: AsyncSession,
    user_id: int,
    text: str,
    *,
    cooldown_sec: float = 2.0,
    force: bool = False,
    max_chars: int = 340,
) -> int:
    """Publish a `speak` command to all online paired devices of a user."""
    cleaned = clean_speech_text(text, max_chars=max_chars)
    if not cleaned:
        return 0

    now = time.monotonic()
    last = _last_spoken_at.get(user_id, 0.0)
    if not force and cooldown_sec > 0 and (now - last) < cooldown_sec:
        return 0

    try:
        rows = (await session.execute(
            select(Device.device_id)
            .join(DevicePairing, DevicePairing.device_id == Device.id)
            .where(
                DevicePairing.user_id == user_id,
                DevicePairing.is_active == True,  # noqa: E712
                Device.status == DeviceStatus.ONLINE,
            )
        )).scalars().all()
    except Exception as exc:
        logger.warning("Failed querying paired online devices", user_id=user_id, error=str(exc))
        return 0

    if not rows:
        return 0

    sent = 0
    for device_id in rows:
        try:
            ok = await mqtt_service.publish(device_id, "speak", {"text": cleaned})
            if ok:
                sent += 1
        except Exception as exc:
            logger.warning("Failed publishing companion speak", device_id=device_id, error=str(exc))

    if sent > 0:
        _last_spoken_at[user_id] = now
    return sent
