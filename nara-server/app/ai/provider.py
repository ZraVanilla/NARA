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


def _parse_keys(raw: str) -> list[str]:
    """Parse comma or semicolon separated list of API keys."""
    if not raw:
        return []
    return [k.strip() for k in raw.replace(";", ",").split(",") if k.strip()]


_key_indices: dict[str, int] = {"gemini": 0, "elevenlabs": 0}



def _get_active_keys(provider: str, raw_keys: str) -> list[str]:
    """Return keys ordered by current round-robin starting point."""
    keys = _parse_keys(raw_keys)
    if not keys:
        return []
    start = _key_indices.get(provider, 0) % len(keys)
    return keys[start:] + keys[:start]


def _mark_key_success(provider: str, key: str, raw_keys: str) -> None:
    keys = _parse_keys(raw_keys)
    if key in keys:
        _key_indices[provider] = keys.index(key)


def _rotate_key(provider: str, raw_keys: str) -> None:
    keys = _parse_keys(raw_keys)
    if keys:
        _key_indices[provider] = (_key_indices.get(provider, 0) + 1) % len(keys)


def _build_client(
    provider: str | None = None,
    api_key: str | None = None,
    base_url: str | None = None,
) -> httpx.AsyncClient:
    active_prov = provider or settings.AI_PROVIDER
    if base_url:
        base = base_url
    else:
        base = PROVIDER_BASE_URLS.get(active_prov, "https://api.openai.com/v1")

    # If api_key not provided, pick current key from pool
    chosen_key = api_key
    if not chosen_key:
        pool = _get_active_keys(active_prov, settings.AI_API_KEY)
        chosen_key = pool[0] if pool else settings.AI_API_KEY

    return httpx.AsyncClient(
        base_url=base,
        headers={
            "Authorization": f"Bearer {chosen_key}",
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

NARA_VOICE_COMPANION_ADDON = """
Mode Suara (Teman Belajar Langsung):
- Kamu sedang mengobrol langsung lewat suara seperti teman belajar yang asyik, hangat, dan suportif.
- Gunakan gaya bicara lisan yang natural dan enak didengar (maksimal 3 kalimat pendek), hindari simbol aneh, daftar bernomor, atau istilah kaku.
- Jika tahu nama siswa atau materi yang sedang dipelajari, sapa atau kaitkan secara alami tanpa berlebihan.
- Tutup jawaban dengan satu pertanyaan balik singkat atau ajakan seru (misal: "Mau coba contoh lain, atau aku kasih tebakan kecil?") agar obrolan terus mengalir.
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
    extra_system_context: str | None = None,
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
    if extra_system_context:
        system = f"{system}\n{extra_system_context.strip()}"
    full_messages = [{"role": "system", "content": system}] + messages

    # Layer 0: primary (with multi-key pool rotation & failover)
    primary_keys = _get_active_keys(settings.AI_PROVIDER, settings.AI_API_KEY)
    if not primary_keys:
        primary_keys = [settings.AI_API_KEY]

    for idx, key in enumerate(primary_keys):
        try:
            async with _build_client(api_key=key) as client:
                res = await _chat_completion(
                    client, full_messages, model or settings.AI_MODEL, temperature, max_tokens
                )
                _mark_key_success(settings.AI_PROVIDER, key, settings.AI_API_KEY)
                return res
        except Exception as e:
            err_msg = str(e)
            is_limit = "429" in err_msg or "ResourceExhausted" in err_msg or "quota" in err_msg.lower()
            key_tag = f"{key[:8]}..." if len(key) > 8 else "***"
            logger.warning(
                "Primary AI provider key failed",
                provider=settings.AI_PROVIDER,
                key=key_tag,
                rate_limit=is_limit,
                error=err_msg,
            )
            _rotate_key(settings.AI_PROVIDER, settings.AI_API_KEY)
            if idx < len(primary_keys) - 1:
                logger.info("Rotating to next API key in pool...", next_index=idx + 1)
                continue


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


async def vision_chat(
    prompt: str,
    image_base64: str,
    education_level: str = "SD",
    subject: str = "informatika",
) -> str:
    """Ask an OpenAI-compatible multimodal model about one JPEG image."""
    system = NARA_SYSTEM_PROMPT.format(
        education_level=education_level,
        subject=subject,
    )
    messages = [
        {"role": "system", "content": system},
        {
            "role": "user",
            "content": [
                {"type": "text", "text": prompt or "Jelaskan gambar ini untuk saya."},
                {
                    "type": "image_url",
                    "image_url": {"url": f"data:image/jpeg;base64,{image_base64}"},
                },
            ],
        },
    ]
    model = settings.AI_VISION_MODEL
    if not model and settings.AI_PROVIDER == "groq":
        model = "meta-llama/llama-4-scout-17b-16e-instruct"
    if not model:
        model = settings.AI_MODEL

    vision_keys = _get_active_keys(settings.AI_PROVIDER, settings.AI_API_KEY)
    if not vision_keys:
        vision_keys = [settings.AI_API_KEY]

    for idx, key in enumerate(vision_keys):
        try:
            async with _build_client(api_key=key) as client:
                res = await _chat_completion(
                    client,
                    messages,
                    model,
                    0.4,
                    384,
                )
                _mark_key_success(settings.AI_PROVIDER, key, settings.AI_API_KEY)
                return res
        except Exception as e:
            logger.warning(
                "Vision request failed on key",
                key=f"{key[:8]}...",
                error=str(e),
            )
            _rotate_key(settings.AI_PROVIDER, settings.AI_API_KEY)
            if idx < len(vision_keys) - 1:
                continue
            raise


async def _gemini_transcribe(audio_file_path: str, language: str = "id") -> str:
    """Transcribe audio natively using Gemini Multimodal Audio API with key rotation."""
    import base64
    import mimetypes
    mime, _ = mimetypes.guess_type(audio_file_path)
    if not mime or not mime.startswith("audio/"):
        mime = "audio/wav"
    with open(audio_file_path, "rb") as f:
        audio_b64 = base64.b64encode(f.read()).decode("ascii")

    prompt = (
        "Transkripsikan persis apa yang diucapkan dalam rekaman audio ini ke dalam teks bahasa Indonesia. "
        "Balas HANYA transkrip teksnya tanpa pengantar, tanpa tanda kutip, dan tanpa komentar tambahan. "
        "Jika audio hanya berisi hening atau derau suara tanpa percakapan, balas teks kosong."
    )
    model = settings.AI_MODEL if "gemini" in settings.AI_MODEL else "gemini-3.5-flash-lite"
    payload = {
        "contents": [
            {
                "parts": [
                    {"text": prompt},
                    {"inline_data": {"mime_type": mime, "data": audio_b64}},
                ]
            }
        ],
        "generationConfig": {
            "temperature": 0.1,
            "maxOutputTokens": 256,
        },
    }

    gemini_keys = _get_active_keys("gemini", settings.AI_API_KEY)
    if not gemini_keys:
        gemini_keys = [settings.AI_API_KEY]

    for idx, key in enumerate(gemini_keys):
        url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={key}"
        try:
            async with httpx.AsyncClient(timeout=45.0) as client:
                resp = await client.post(url, json=payload)
                resp.raise_for_status()
                data = resp.json()
                candidates = data.get("candidates", [])
                if candidates and "content" in candidates[0]:
                    parts = candidates[0]["content"].get("parts", [])
                    if parts and "text" in parts[0]:
                        _mark_key_success("gemini", key, settings.AI_API_KEY)
                        return parts[0]["text"].strip()
                return ""
        except Exception as e:
            logger.warning("Gemini transcription failed on key", key=f"{key[:8]}...", error=str(e))
            _rotate_key("gemini", settings.AI_API_KEY)
            if idx < len(gemini_keys) - 1:
                continue
            raise



async def transcribe_audio(audio_file_path: str, language: str = "id") -> str:
    """Speech-to-text via Gemini native multimodal audio or OpenAI Whisper-compatible API."""
    if settings.AI_PROVIDER == "gemini":
        try:
            return await _gemini_transcribe(audio_file_path, language=language)
        except Exception as e:
            logger.warning("Gemini native transcription failed", error=str(e))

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


DEFAULT_ELEVENLABS_VOICE_ID = "EXAVITQu4vr4xnSDxMaL"  # Sarah / Bella (premade, Free Tier OK)

ELEVENLABS_VOICE_MAP = {
    "nara": DEFAULT_ELEVENLABS_VOICE_ID,
    "default": DEFAULT_ELEVENLABS_VOICE_ID,
    "alloy": DEFAULT_ELEVENLABS_VOICE_ID,
    "bella": DEFAULT_ELEVENLABS_VOICE_ID,
    "sarah": DEFAULT_ELEVENLABS_VOICE_ID,
    "nara_alt": "U3dExJoUNcmTY5H6GMuG",
}

AVAILABLE_VOICES_CATALOG = [
    {
        "id": "bella",
        "name": "Sarah / Bella (ElevenLabs)",
        "provider": "elevenlabs",
        "voice_id": DEFAULT_ELEVENLABS_VOICE_ID,
        "gender": "female",
        "description": "Suara cewek hangat & ekspresif (Default NARA, Free Tier aktif)",
        "recommended": True,
    },
    {
        "id": "nara_alt",
        "name": "NARA Alt (ElevenLabs)",
        "provider": "elevenlabs",
        "voice_id": "U3dExJoUNcmTY5H6GMuG",
        "gender": "female",
        "description": "Suara cewek alternatif ElevenLabs",
        "recommended": False,
    },
]


def get_available_voices() -> list[dict]:
    """Return NARA's ElevenLabs female voice catalog."""
    return AVAILABLE_VOICES_CATALOG


async def _elevenlabs_tts(text: str, voice: str = "bella") -> bytes:
    """Generate expressive speech via ElevenLabs Multilingual v2 with multi-key rotation."""
    if not settings.ELEVENLABS_API_KEY:
        raise ValueError("ELEVENLABS_API_KEY is not configured")

    voice_id = ELEVENLABS_VOICE_MAP.get((voice or "bella").lower(), DEFAULT_ELEVENLABS_VOICE_ID)
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{voice_id}"
    payload = {
        "text": text,
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.5,
            "similarity_boost": 0.75,
        },
    }

    eleven_keys = _get_active_keys("elevenlabs", settings.ELEVENLABS_API_KEY)
    if not eleven_keys:
        eleven_keys = [settings.ELEVENLABS_API_KEY]

    for idx, key in enumerate(eleven_keys):
        headers = {
            "xi-api-key": key,
            "Content-Type": "application/json",
        }
        try:
            async with httpx.AsyncClient(timeout=30.0) as client:
                resp = await client.post(url, json=payload, headers=headers)
                resp.raise_for_status()
                _mark_key_success("elevenlabs", key, settings.ELEVENLABS_API_KEY)
                return resp.content
        except Exception as e:
            err_msg = str(e)
            is_limit = "402" in err_msg or "429" in err_msg or "quota" in err_msg.lower() or "character_limit" in err_msg.lower()
            key_tag = f"{key[:8]}..." if len(key) > 8 else "***"
            logger.warning(
                "ElevenLabs TTS key failed",
                key=key_tag,
                rate_limit=is_limit,
                error=err_msg,
            )
            _rotate_key("elevenlabs", settings.ELEVENLABS_API_KEY)
            if idx < len(eleven_keys) - 1:
                logger.info("Rotating to next ElevenLabs key in pool...", next_index=idx + 1)
                continue
            raise RuntimeError(f"All ElevenLabs keys failed: {e}")

    raise RuntimeError("ElevenLabs TTS returned no audio data")



GEMINI_VOICE_MAP = {
    "alloy": "Kore",
    "kore": "Kore",
    "nova": "Kore",
    "shimmer": "Aoede",
    "aoede": "Aoede",
    "echo": "Puck",
    "puck": "Puck",
    "fable": "Puck",
    "onyx": "Charon",
    "charon": "Charon",
    "fenrir": "Fenrir",
}


async def _gemini_tts(text: str, voice: str = "alloy") -> bytes:
    """Generate expressive conversational audio using Gemini Native TTS."""
    import base64
    target_voice = GEMINI_VOICE_MAP.get(voice.lower(), "Kore")
    model = "gemini-3.8-flash-lite-tts"

    payload = {
        "contents": [{"parts": [{"text": text}]}],
        "generationConfig": {
            "responseModalities": ["AUDIO"],
            "speechConfig": {
                "voiceConfig": {
                    "prebuiltVoiceConfig": {
                        "voiceName": target_voice,
                    }
                }
            },
        },
    }

    gemini_keys = _get_active_keys("gemini", settings.AI_API_KEY)
    if not gemini_keys:
        gemini_keys = [settings.AI_API_KEY]

    for idx, key in enumerate(gemini_keys):
        url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={key}"
        try:
            async with httpx.AsyncClient(timeout=30.0) as client:
                resp = await client.post(url, json=payload)
                resp.raise_for_status()
                data = resp.json()
                candidates = data.get("candidates", [])
                if candidates and "content" in candidates[0]:
                    parts = candidates[0]["content"].get("parts", [])
                    for part in parts:
                        if "inlineData" in part and "data" in part["inlineData"]:
                            _mark_key_success("gemini", key, settings.AI_API_KEY)
                            return base64.b64decode(part["inlineData"]["data"])
        except Exception as e:
            logger.warning(
                "Gemini TTS request failed on key",
                key=f"{key[:8]}...",
                voice=target_voice,
                error=str(e),
            )
            _rotate_key("gemini", settings.AI_API_KEY)
            if idx < len(gemini_keys) - 1:
                continue
            raise RuntimeError(f"All Gemini TTS keys failed: {e}")

    raise RuntimeError("Gemini TTS returned no audio data")


async def generate_speech(text: str, voice: str = "nara", as_pcm: bool = False) -> bytes:
    """Text-to-speech — uses NARA's single ElevenLabs voice (WAotVoK2Yv2ufjocfYYs).

    Falls back to Edge TTS only if all ElevenLabs keys fail or run out of quota.
    When ``as_pcm`` is True the audio is re-encoded to 16 kHz mono 16-bit PCM WAV for ESP32.
    """
    if settings.ELEVENLABS_API_KEY:
        try:
            mp3_bytes = await _elevenlabs_tts(text, voice or "nara")
            if as_pcm:
                return await audio_to_pcm_wav(mp3_bytes, sample_rate=16000)
            return mp3_bytes
        except Exception as e:
            logger.warning("ElevenLabs TTS failed, falling back to Edge TTS", error=str(e))

    # Emergency fallback if ElevenLabs quota is exhausted
    mp3 = await _edge_tts(text, "gadis")
    if as_pcm:
        return await audio_to_pcm_wav(mp3, sample_rate=16000)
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
            "kore": "id-ID-GadisNeural",
            "aoede": "id-ID-GadisNeural",
            "puck": "id-ID-ArdiNeural",
            "charon": "id-ID-ArdiNeural",
        }
        edge_voice = voice_map.get(voice.lower(), "id-ID-GadisNeural")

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


async def audio_to_pcm_wav(audio_bytes: bytes, sample_rate: int = 16000) -> bytes:
    """Decode audio bytes (MP3 or WAV) into a 16-bit mono PCM WAV file via bundled ffmpeg.

    Frees the ESP32 from having to decode MP3 — the device only needs to
    strip the WAV header and feed raw PCM (S16LE) to its I2S DMA.
    """
    import asyncio
    import os
    import subprocess
    import tempfile

    import imageio_ffmpeg

    ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()

    with tempfile.NamedTemporaryFile(delete=False, suffix=".bin") as fin:
        fin.write(audio_bytes)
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


mp3_to_pcm_wav = audio_to_pcm_wav

