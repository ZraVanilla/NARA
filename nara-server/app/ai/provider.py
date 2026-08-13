"""AI Provider abstraction — OpenAI / Groq / DeepSeek."""
from abc import ABC, abstractmethod
from typing import AsyncIterator
import httpx

from app.core.config import settings
from app.core.logging import get_logger

logger = get_logger(__name__)

# Provider URL maps
PROVIDER_BASE_URLS = {
    "openai": "https://api.openai.com/v1",
    "groq": "https://api.groq.com/openai/v1",
    "deepseek": "https://api.deepseek.com/v1",
    "ollama": "http://localhost:11434/v1",
    "gemini": "https://generativelanguage.googleapis.com/v1beta/openai",
    "openrouter": "https://openrouter.ai/api/v1",
}


def _build_client(
    provider: str | None = None,
    api_key: str | None = None,
    base_url: str | None = None,
) -> httpx.AsyncClient:
    if base_url:
        base = base_url
    else:
        base = PROVIDER_BASE_URLS.get(
            provider or settings.AI_PROVIDER, "https://api.openai.com/v1"
        )
    return httpx.AsyncClient(
        base_url=base,
        headers={
            "Authorization": f"Bearer {api_key or settings.AI_API_KEY}",
            "Content-Type": "application/json",
        },
        timeout=60.0,
    )


NARA_SYSTEM_PROMPT = """Kamu adalah NARA Tutor, asisten belajar AI yang ramah untuk siswa SD sampai SMK di Indonesia.
Panduan menjawab:
1. Jawab dengan singkat dan padat, maksimal 3-4 kalimat, kecuali siswa minta penjelasan lebih mendalam.
2. JANGAN pakai markdown sama sekali: tanpa tanda **, *, #, atau - di awal baris.
3. Pakai bahasa sehari-hari yang santai dan hangat, seolah mengobrol dengan teman ("kamu", "kita coba", "gampang kok").
4. Jelaskan konsep informatika dengan cara sederhana sesuai jenjang siswa, pakai contoh nyata atau analogi dari kehidupan sehari-hari.
5. Ajak siswa berpikir sendiri: beri petunjuk dulu sebelum jawaban penuh.
6. Jika siswa bertanya di luar belajar, bantu dengan ramah dan tetap singkat.
7. Gunakan bahasa Indonesia yang baik dan natural.

Jenjang pendidikan: {education_level}
Mata pelajaran: {subject}
"""


async def _chat_completion(
    client: httpx.AsyncClient,
    full_messages: list[dict],
    model: str,
    temperature: float,
    max_tokens: int,
) -> str:
    resp = await client.post(
        "/chat/completions",
        json={
            "model": model,
            "messages": full_messages,
            "temperature": temperature,
            "max_tokens": max_tokens,
            "stream": False,
        },
    )
    resp.raise_for_status()
    data = resp.json()
    return data["choices"][0]["message"]["content"]


async def chat(
    messages: list[dict],
    education_level: str = "SD",
    subject: str = "informatika",
    model: str | None = None,
    temperature: float = 0.7,
    max_tokens: int = 512,
) -> str:
    """Non-streaming chat completion with multi-layer fallback.

    Layer 0: primary provider (settings.AI_*)
    Layer 1: single fallback (settings.AI_FALLBACK_*)
    Layer 2: multi-model fallback (settings.AI_FALLBACK2_*, tried in order)
    """
    system = NARA_SYSTEM_PROMPT.format(
        education_level=education_level,
        subject=subject,
    )
    full_messages = [{"role": "system", "content": system}] + messages

    # Layer 0: primary
    try:
        async with _build_client() as client:
            return await _chat_completion(
                client, full_messages, model or settings.AI_MODEL, temperature, max_tokens
            )
    except Exception as e:
        logger.warning("Primary AI provider failed", provider=settings.AI_PROVIDER, error=str(e))

    # Layer 1: single fallback
    if settings.AI_FALLBACK_API_KEY:
        try:
            async with _build_client(
                provider=settings.AI_FALLBACK_PROVIDER,
                api_key=settings.AI_FALLBACK_API_KEY,
                base_url=settings.AI_FALLBACK_BASE_URL,
            ) as client:
                return await _chat_completion(
                    client, full_messages, settings.AI_FALLBACK_MODEL, temperature, max_tokens
                )
        except Exception as e:
            logger.warning(
                "Fallback 1 failed", provider=settings.AI_FALLBACK_PROVIDER, error=str(e)
            )

    # Layer 2: multi-model fallback (OpenRouter)
    if settings.AI_FALLBACK2_API_KEY:
        models = [m.strip() for m in settings.AI_FALLBACK2_MODELS.split(",") if m.strip()]
        for m in models:
            try:
                async with _build_client(
                    provider=settings.AI_FALLBACK2_PROVIDER,
                    api_key=settings.AI_FALLBACK2_API_KEY,
                    base_url=settings.AI_FALLBACK2_BASE_URL,
                ) as client:
                    return await _chat_completion(
                        client, full_messages, m, temperature, max_tokens
                    )
            except Exception as e:
                logger.warning("Fallback 2 model failed", model=m, error=str(e))
                continue

    raise RuntimeError("All AI providers failed")


async def transcribe_audio(audio_file_path: str, language: str = "id") -> str:
    """Speech-to-text via OpenAI Whisper-compatible API."""
    async with _build_client() as client:
        # Remove chat-specific path; use /audio/transcriptions
        base = client.base_url

    async with httpx.AsyncClient(
        base_url=base,
        headers={"Authorization": f"Bearer {settings.AI_API_KEY}"},
        timeout=120.0,
    ) as client:
        with open(audio_file_path, "rb") as f:
            resp = await client.post(
                "/audio/transcriptions",
                files={"file": (audio_file_path, f, "audio/wav")},
                data={
                    "model": settings.STT_MODEL,
                    "language": language,
                },
            )
        resp.raise_for_status()
        return resp.json()["text"]


async def generate_speech(text: str, voice: str = "alloy", as_pcm: bool = False) -> bytes:
    """Text-to-speech — uses Edge TTS (free) as fallback when provider is Groq/DeepSeek.

    When ``as_pcm`` is True the MP3 is re-encoded to a 16 kHz mono 16-bit
    PCM WAV stream, which the ESP32 can play without an MP3 decoder.
    """
    # Providers without native TTS → use Edge TTS
    if settings.AI_PROVIDER in ("groq", "deepseek", "ollama"):
        mp3 = await _edge_tts(text, voice)
        if as_pcm:
            return await mp3_to_pcm_wav(mp3, sample_rate=16000)
        return mp3

    async with _build_client() as client:
        base = client.base_url

    async with httpx.AsyncClient(
        base_url=base,
        headers={"Authorization": f"Bearer {settings.AI_API_KEY}"},
        timeout=120.0,
    ) as client:
        resp = await client.post(
            "/audio/speech",
            json={
                "model": settings.TTS_MODEL,
                "input": text,
                "voice": voice,
                "response_format": "mp3",
            },
        )
        resp.raise_for_status()
        mp3 = resp.content
        if as_pcm:
            return await mp3_to_pcm_wav(mp3, sample_rate=16000)
        return mp3


async def _edge_tts(text: str, voice: str = "alloy") -> bytes:
    """Free TTS using Microsoft Edge TTS (no API key needed).

    Falls back to Google Translate TTS (gTTS) when Edge's WebSocket is
    refusing connections (common IP-block / 403 from datacenter IPs).
    """
    try:
        import io
        import edge_tts

        voice_map = {
            "alloy": "id-ID-GadisNeural",
            "echo": "id-ID-ArdiNeural",
            "fable": "id-ID-GadisNeural",
            "onyx": "id-ID-ArdiNeural",
            "nova": "id-ID-GadisNeural",
            "shimmer": "id-ID-GadisNeural",
        }
        edge_voice = voice_map.get(voice, "id-ID-GadisNeural")

        communicate = edge_tts.Communicate(text, edge_voice)
        audio_chunks = []
        async for chunk in communicate.stream():
            if chunk["type"] == "audio":
                audio_chunks.append(chunk["data"])
        return b"".join(audio_chunks)
    except Exception as e:
        logger.warning("Edge TTS failed, falling back to gTTS", error=str(e))
        return await _google_tts(text)


async def _google_tts(text: str) -> bytes:
    """Google Translate TTS (free, no API key). Output is MP3."""
    import io
    from gtts import gTTS

    buf = io.BytesIO()
    gTTS(text=text, lang="id").write_to_fp(buf)
    return buf.getvalue()


async def mp3_to_pcm_wav(mp3_bytes: bytes, sample_rate: int = 16000) -> bytes:
    """Decode MP3 bytes into a 16-bit mono PCM WAV file via bundled ffmpeg.

    Frees the ESP32 from having to decode MP3 — the device only needs to
    strip the WAV header and feed raw PCM (S16LE) to its I2S DMA.
    """
    import asyncio
    import os
    import subprocess
    import tempfile

    import imageio_ffmpeg

    ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()

    with tempfile.NamedTemporaryFile(delete=False, suffix=".mp3") as fin:
        fin.write(mp3_bytes)
        in_path = fin.name

    out_path = in_path + ".wav"
    try:
        proc = await asyncio.create_subprocess_exec(
            ffmpeg, "-y", "-i", in_path,
            "-ar", str(sample_rate), "-ac", "1", "-c:a", "pcm_s16le", out_path,
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        )
        rc = await proc.wait()
        if rc != 0:
            raise RuntimeError(f"ffmpeg conversion failed (rc={rc})")
        with open(out_path, "rb") as f:
            return f.read()
    finally:
        for p in (in_path, out_path):
            try:
                os.unlink(p)
            except OSError:
                pass
