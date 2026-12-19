"""Media Proxy Router for NARA ESP32-S3 Console.

Offloads heavy HTTPS/codec work from ESP32-S3 to nara-server:
- Public Music / Lo-Fi / Radio discovery via Radio Browser API (no API key required)
- Real-time FFmpeg audio transcoding to ESP32-friendly PCM 16kHz mono (I2S MAX98357) or MP3 64kbps
- YouTube search + MJPEG (320x180 @ 10 FPS) & Audio proxy for ESP32-S3 TFT + esp_jpeg
"""
from __future__ import annotations

import asyncio
import os
from pathlib import Path
import random
import re
import shutil
import sys
from typing import AsyncIterator

import httpx
from fastapi import APIRouter, Depends, HTTPException, Query
from fastapi.responses import Response, StreamingResponse
from sqlalchemy import select
from sqlalchemy.ext.asyncio import AsyncSession

from app.ai.youtube import search_youtube
from app.core.database import get_session
from app.core.logging import get_logger
from app.education.models import Material
from app.materials.book_catalog import textbook_lesson, textbook_lessons
from app.practice.models import Question, QuestionType

logger = get_logger(__name__)

router = APIRouter(prefix="/api/media", tags=["Media Proxy (ESP32)"])

RADIO_BROWSER_BASE = "https://de1.api.radio-browser.info/json/stations"
_VALID_YT_ID = re.compile(r"^[A-Za-z0-9_-]{6,16}$")

# Curated fallback stations if Radio Browser API is temporarily unreachable
_FALLBACK_STATIONS = [
    {
        "id": "lofi-girl-fallback",
        "name": "Lofi 24/7 Study Radio",
        "tags": "lofi,study,chill",
        "country": "Global",
        "bitrate": 128,
        "stream_url": "https://play.streamafrica.net/lofiradio",
    },
    {
        "id": "chillhop-fallback",
        "name": "Chillsky Study Beats",
        "tags": "chill,lofi,instrumental",
        "country": "Global",
        "bitrate": 128,
        "stream_url": "https://lfhh.radioca.st/stream",
    },
    {
        "id": "classical-focus-fallback",
        "name": "Classical Focus Piano",
        "tags": "classical,piano,study",
        "country": "Global",
        "bitrate": 128,
        "stream_url": "https://stream.srg-ssr.ch/m/rsc_de/mp3_128",
    },
]


def _find_bin(name: str) -> str | None:
    venv_bin = os.path.join(os.path.dirname(sys.executable), name)
    if os.path.isfile(venv_bin) and os.access(venv_bin, os.X_OK):
        return venv_bin
    return shutil.which(name)


async def _terminate_proc(proc: asyncio.subprocess.Process | None) -> None:
    if proc is None or proc.returncode is not None:
        return
    try:
        proc.terminate()
    except ProcessLookupError:
        return
    try:
        await asyncio.wait_for(proc.wait(), timeout=2.0)
    except asyncio.TimeoutError:
        try:
            proc.kill()
        except ProcessLookupError:
            pass


async def _stream_piped_subprocesses(
    src_cmd: list[str],
    dst_cmd: list[str],
    chunk_size: int = 4096,
) -> AsyncIterator[bytes]:
    """Pipe src_cmd stdout -> dst_cmd stdin via kernel pipe and yield dst_cmd stdout."""
    r_fd, w_fd = os.pipe()
    src_proc: asyncio.subprocess.Process | None = None
    dst_proc: asyncio.subprocess.Process | None = None
    try:
        src_proc = await asyncio.create_subprocess_exec(
            *src_cmd,
            stdout=w_fd,
            stderr=asyncio.subprocess.DEVNULL,
        )
        dst_proc = await asyncio.create_subprocess_exec(
            *dst_cmd,
            stdin=r_fd,
            stdout=asyncio.subprocess.PIPE,
            stderr=asyncio.subprocess.DEVNULL,
        )
    finally:
        os.close(r_fd)
        os.close(w_fd)

    try:
        assert dst_proc.stdout is not None
        while True:
            chunk = await dst_proc.stdout.read(chunk_size)
            if not chunk:
                break
            yield chunk
    finally:
        await _terminate_proc(dst_proc)
        await _terminate_proc(src_proc)


async def _stream_piped_mjpeg(
    src_cmd: list[str],
    dst_cmd: list[str],
) -> AsyncIterator[bytes]:
    """Pipe src_cmd stdout -> ffmpeg MJPEG stdin and yield multipart/x-mixed-replace frames."""
    buf = bytearray()
    async for chunk in _stream_piped_subprocesses(src_cmd, dst_cmd, chunk_size=8192):
        buf.extend(chunk)
        while True:
            soi = buf.find(b"\xff\xd8")
            if soi < 0:
                buf.clear()
                break
            eoi = buf.find(b"\xff\xd9", soi + 2)
            if eoi < 0:
                if soi > 0:
                    del buf[:soi]
                break
            frame = bytes(buf[soi : eoi + 2])
            del buf[: eoi + 2]
            yield (
                b"--frame\r\n"
                b"Content-Type: image/jpeg\r\n"
                + f"Content-Length: {len(frame)}\r\n\r\n".encode("ascii")
                + frame
                + b"\r\n"
            )


def _validate_http_url(url: str) -> str:
    clean = (url or "").strip()
    if not (clean.startswith("http://") or clean.startswith("https://")):
        raise HTTPException(status_code=400, detail="URL harus diawali http:// atau https://")
    return clean


async def _stream_subprocess(cmd: list[str], chunk_size: int = 4096) -> AsyncIterator[bytes]:
    proc = await asyncio.create_subprocess_exec(
        *cmd,
        stdout=asyncio.subprocess.PIPE,
        stderr=asyncio.subprocess.DEVNULL,
    )
    try:
        assert proc.stdout is not None
        while True:
            chunk = await proc.stdout.read(chunk_size)
            if not chunk:
                break
            yield chunk
    finally:
        if proc.returncode is None:
            proc.terminate()
            try:
                await asyncio.wait_for(proc.wait(), timeout=2.0)
            except asyncio.TimeoutError:
                proc.kill()


async def _stream_mjpeg(cmd: list[str]) -> AsyncIterator[bytes]:
    """Read raw concatenated JPEG frames from ffmpeg stdout and wrap as multipart MJPEG."""
    proc = await asyncio.create_subprocess_exec(
        *cmd,
        stdout=asyncio.subprocess.PIPE,
        stderr=asyncio.subprocess.DEVNULL,
    )
    buf = bytearray()
    try:
        assert proc.stdout is not None
        while True:
            chunk = await proc.stdout.read(8192)
            if not chunk:
                break
            buf.extend(chunk)
            while True:
                soi = buf.find(b"\xff\xd8")
                if soi < 0:
                    buf.clear()
                    break
                eoi = buf.find(b"\xff\xd9", soi + 2)
                if eoi < 0:
                    if soi > 0:
                        del buf[:soi]
                    break
                frame = bytes(buf[soi : eoi + 2])
                del buf[: eoi + 2]
                yield (
                    b"--frame\r\n"
                    b"Content-Type: image/jpeg\r\n"
                    + f"Content-Length: {len(frame)}\r\n\r\n".encode("ascii")
                    + frame
                    + b"\r\n"
                )
    finally:
        if proc.returncode is None:
            proc.terminate()
            try:
                await asyncio.wait_for(proc.wait(), timeout=2.0)
            except asyncio.TimeoutError:
                proc.kill()


@router.get("/music/stations")
async def list_music_stations(
    tag: str = Query("lofi", min_length=1, max_length=32, description="Genre/tag: lofi, piano, jazz, pop, indonesia"),
    limit: int = Query(8, ge=1, le=20),
):
    """Cari stasiun musik/radio publik dari Radio Browser API (siap stream ke ESP32-S3)."""
    safe_tag = re.sub(r"[^a-zA-Z0-9 _-]", "", tag).strip() or "lofi"
    url = f"{RADIO_BROWSER_BASE}/bytag/{safe_tag}"
    try:
        async with httpx.AsyncClient(timeout=10.0, headers={"User-Agent": "NARA-Console/1.0"}) as client:
            resp = await client.get(
                url,
                params={
                    "limit": limit * 2,
                    "order": "clickcount",
                    "reverse": "true",
                    "hidebroken": "true",
                },
            )
            resp.raise_for_status()
            raw = resp.json()
        stations = []
        for item in raw:
            stream_url = (item.get("url_resolved") or item.get("url") or "").strip()
            if not stream_url.startswith(("http://", "https://")):
                continue
            stations.append(
                {
                    "id": item.get("stationuuid", ""),
                    "name": (item.get("name") or "Unknown Station").strip()[:48],
                    "tags": (item.get("tags") or "")[:64],
                    "country": item.get("countrycode") or "",
                    "bitrate": item.get("bitrate") or 0,
                    "stream_url": stream_url,
                }
            )
            if len(stations) >= limit:
                break
        if stations:
            return {"source": "radio-browser", "tag": safe_tag, "count": len(stations), "stations": stations}
    except Exception as exc:
        logger.warning("Radio Browser API fallback (tag=%s): %s", safe_tag, exc)

    return {
        "source": "fallback",
        "tag": safe_tag,
        "count": len(_FALLBACK_STATIONS[:limit]),
        "stations": _FALLBACK_STATIONS[:limit],
    }


@router.get("/music/stream")
async def proxy_music_stream(
    url: str = Query(..., description="Stream URL dari /api/media/music/stations"),
    format: str = Query("mp3", pattern="^(mp3|pcm)$", description="mp3 (64k mono) atau pcm (16kHz 16-bit LE mono I2S)"),
):
    """Transcode real-time stream musik/radio publik ke format ringan ESP32-S3."""
    clean_url = _validate_http_url(url)
    ffmpeg = _find_bin("ffmpeg")
    if not ffmpeg:
        raise HTTPException(status_code=503, detail="ffmpeg tidak ditemukan di server")

    if format == "pcm":
        cmd = [
            ffmpeg, "-hide_banner", "-loglevel", "error",
            "-reconnect", "1", "-reconnect_streamed", "1", "-reconnect_delay_max", "5",
            "-i", clean_url,
            "-vn", "-ac", "1", "-ar", "16000", "-f", "s16le", "pipe:1",
        ]
        media_type = "audio/L16; rate=16000; channels=1"
    else:
        cmd = [
            ffmpeg, "-hide_banner", "-loglevel", "error",
            "-reconnect", "1", "-reconnect_streamed", "1", "-reconnect_delay_max", "5",
            "-i", clean_url,
            "-vn", "-ac", "1", "-ar", "22050", "-b:a", "64k", "-f", "mp3", "pipe:1",
        ]
        media_type = "audio/mpeg"

    return StreamingResponse(_stream_subprocess(cmd), media_type=media_type)


def _build_ytdlp_pipe_cmd(video_id: str, audio_only: bool) -> list[str]:
    if not _VALID_YT_ID.match(video_id):
        raise HTTPException(status_code=400, detail="video_id YouTube tidak valid")
    ytdlp = _find_bin("yt-dlp")
    if not ytdlp:
        raise HTTPException(
            status_code=503,
            detail="yt-dlp belum terinstall di server (install via: pip install yt-dlp)",
        )
    fmt = (
        "bestaudio/best"
        if audio_only
        else "bestvideo[height<=480][vcodec^=avc1]/bestvideo[height<=360][vcodec^=avc1]/bestvideo[height<=480]/best"
    )
    cmd = [ytdlp, "--no-warnings", "--remote-components", "ejs:github"]
    node_bin = _find_bin("node")
    if node_bin:
        cmd.extend(["--js-runtimes", f"node:{node_bin}"])
    cmd.extend(["-f", fmt, "-o", "-", f"https://www.youtube.com/watch?v={video_id}"])
    return cmd


@router.get("/youtube/search")
async def media_youtube_search(
    q: str = Query(..., min_length=1, max_length=100),
    limit: int = Query(5, ge=1, le=10),
):
    """Cari video YouTube edukasi untuk diputar di konsol NARA."""
    videos = await search_youtube(q, limit=limit)
    return {"query": q, "count": len(videos), "videos": videos}


@router.get("/youtube/mjpeg")
async def proxy_youtube_mjpeg(
    v: str = Query(..., description="YouTube video ID (11 karakter)"),
    w: int = Query(320, ge=160, le=480),
    h: int = Query(180, ge=90, le=320),
    fps: int = Query(10, ge=3, le=15),
):
    """Proxy YouTube -> MJPEG stream ringan untuk layar TFT ILI9488 + esp_jpeg di ESP32-S3."""
    ffmpeg = _find_bin("ffmpeg")
    if not ffmpeg:
        raise HTTPException(status_code=503, detail="ffmpeg tidak ditemukan di server")
    yt_cmd = _build_ytdlp_pipe_cmd(v, audio_only=False)
    ff_cmd = [
        ffmpeg, "-hide_banner", "-loglevel", "error",
        "-re", "-i", "pipe:0",
        "-an",
        "-vf", f"fps={fps},scale={w}:{h}:flags=lanczos:force_original_aspect_ratio=decrease,pad={w}:{h}:(ow-iw)/2:(oh-ih)/2:black,unsharp=3:3:0.7:3:3:0.0",
        "-q:v", "4", "-f", "image2pipe", "-vcodec", "mjpeg", "-flush_packets", "1", "pipe:1",
    ]
    return StreamingResponse(
        _stream_piped_mjpeg(yt_cmd, ff_cmd),
        media_type="multipart/x-mixed-replace; boundary=frame",
    )


@router.get("/youtube/audio")
async def proxy_youtube_audio(
    v: str = Query(..., description="YouTube video ID"),
    format: str = Query("pcm", pattern="^(mp3|pcm)$"),
):
    """Proxy YouTube -> Audio 16kHz mono PCM (I2S MAX98357) atau MP3 64kbps."""
    ffmpeg = _find_bin("ffmpeg")
    if not ffmpeg:
        raise HTTPException(status_code=503, detail="ffmpeg tidak ditemukan di server")
    yt_cmd = _build_ytdlp_pipe_cmd(v, audio_only=True)
    if format == "pcm":
        ff_cmd = [
            ffmpeg, "-hide_banner", "-loglevel", "error",
            "-re", "-i", "pipe:0",
            "-vn", "-ac", "1", "-ar", "16000", "-f", "s16le", "pipe:1",
        ]
        media_type = "audio/L16; rate=16000; channels=1"
    else:
        ff_cmd = [
            ffmpeg, "-hide_banner", "-loglevel", "error",
            "-re", "-i", "pipe:0",
            "-vn", "-ac", "1", "-ar", "22050", "-b:a", "64k", "-f", "mp3", "pipe:1",
        ]
        media_type = "audio/mpeg"
    return StreamingResponse(_stream_piped_subprocesses(yt_cmd, ff_cmd), media_type=media_type)


_CACHE_DIR = "/tmp/nara_yt_cache"
_CACHE_TASKS: dict[str, asyncio.Task] = {}


def _ensure_yt_cache_download(video_id: str, yt_cmd_base: list[str]) -> str:
    """Start a detached full-speed background download to /tmp/nara_yt_cache/{id}.mp4 if not cached."""
    os.makedirs(_CACHE_DIR, exist_ok=True)
    cache_path = os.path.join(_CACHE_DIR, f"{video_id}.mp4")
    if os.path.isfile(cache_path) and os.path.getsize(cache_path) > 65536:
        return cache_path

    existing = _CACHE_TASKS.get(video_id)
    if existing is not None and not existing.done():
        return cache_path

    async def _bg_download() -> None:
        tmp_path = os.path.join(_CACHE_DIR, f"{video_id}.dl.mp4")
        cmd = [*yt_cmd_base, "-o", tmp_path, f"https://www.youtube.com/watch?v={video_id}"]
        try:
            proc = await asyncio.create_subprocess_exec(
                *cmd,
                stdout=asyncio.subprocess.DEVNULL,
                stderr=asyncio.subprocess.DEVNULL,
            )
            await proc.wait()
            if proc.returncode == 0 and os.path.isfile(tmp_path) and os.path.getsize(tmp_path) > 65536:
                os.replace(tmp_path, cache_path)
                logger.info("YouTube cache siap untuk seek instan: %s", cache_path)
            elif os.path.exists(tmp_path):
                os.remove(tmp_path)
        except Exception as exc:
            logger.warning("Background cache gagal (%s): %s", video_id, exc)
        finally:
            _CACHE_TASKS.pop(video_id, None)

    _CACHE_TASKS[video_id] = asyncio.create_task(_bg_download())
    return cache_path


def _find_readable_cache_file(video_id: str) -> str | None:
    """Return completed .mp4 or in-progress .dl.mp4.part (YouTube format 18 has moov at start -> instant seek!)."""
    for name in (f"{video_id}.mp4", f"{video_id}.dl.mp4", f"{video_id}.dl.mp4.part"):
        p = os.path.join(_CACHE_DIR, name)
        if os.path.isfile(p) and os.path.getsize(p) > 512 * 1024:
            return p
    return None


async def _stream_yt_av_cached(
    video_id: str,
    yt_cmd_base: list[str],
    ff_base_args: list[str],
    start: int,
    chunk_size: int = 32768,
) -> AsyncIterator[bytes]:
    """Stream YouTube A/V: instant <0.2s seek from local .mp4 or growing .part file!"""
    ffmpeg = _find_bin("ffmpeg")
    assert ffmpeg is not None

    _ensure_yt_cache_download(video_id, yt_cmd_base)

    # Wait briefly (up to 1.5s) if background download just started so we can seek locally
    local_file = _find_readable_cache_file(video_id)
    if local_file is None and start > 0:
        for _ in range(15):
            await asyncio.sleep(0.1)
            local_file = _find_readable_cache_file(video_id)
            if local_file is not None:
                break

    if local_file is not None:
        # Instant local seek (~0.17s) from cached MP4 or growing .part file!
        ff_cmd = [ffmpeg, "-hide_banner", "-loglevel", "error"]
        if start > 0:
            ff_cmd.extend(["-ss", str(start)])
        ff_cmd.extend(["-i", local_file, *ff_base_args])
        async for chunk in _stream_subprocess(ff_cmd, chunk_size=chunk_size):
            yield chunk
        return

    # Fallback: live pipe if file hasn't started writing yet
    yt_cmd = [*yt_cmd_base, "-o", "-", f"https://www.youtube.com/watch?v={video_id}"]
    ff_cmd = [ffmpeg, "-hide_banner", "-loglevel", "error", "-i", "pipe:0"]
    if start > 0:
        ff_cmd.extend(["-ss", str(start)])
    ff_cmd.extend(ff_base_args)
    async for chunk in _stream_piped_subprocesses(yt_cmd, ff_cmd, chunk_size=chunk_size):
        yield chunk


@router.get("/youtube/av")
async def proxy_youtube_av(
    v: str = Query(..., description="YouTube video ID (11 karakter)"),
    w: int = Query(368, ge=160, le=480),
    h: int = Query(208, ge=90, le=320),
    fps: int = Query(20, ge=3, le=24),
    start: int = Query(0, ge=0, le=36000, description="Mulai dari detik ke-N (untuk seek +/-10s)"),
):
    """Proxy YouTube -> Single muxed A/V stream (MJPEG + PCM dalam Matroska) dengan sinkronisasi A/V & seek."""
    ffmpeg = _find_bin("ffmpeg")
    if not ffmpeg:
        raise HTTPException(status_code=503, detail="ffmpeg tidak ditemukan di server")
    if not _VALID_YT_ID.match(v):
        raise HTTPException(status_code=400, detail="video_id YouTube tidak valid")
    ytdlp = _find_bin("yt-dlp")
    if not ytdlp:
        raise HTTPException(status_code=503, detail="yt-dlp belum terinstall di server")

    yt_cmd_base = [ytdlp, "--no-warnings", "--remote-components", "ejs:github"]
    node_bin = _find_bin("node")
    if node_bin:
        yt_cmd_base.extend(["--js-runtimes", f"node:{node_bin}"])
    # Format 18 = muxed 360p H.264+AAC (1 stream, startup cepat & A/V sudah sinkron dari YouTube)
    yt_cmd_base.extend(["-f", "18/best[height<=480]/best"])

    ff_base_args = [
        "-vf", f"fps={fps},scale={w}:{h}:flags=lanczos:force_original_aspect_ratio=decrease,pad={w}:{h}:(ow-iw)/2:(oh-ih)/2:black,unsharp=3:3:0.6:3:3:0.0",
        "-c:v", "mjpeg", "-q:v", "5",
        "-c:a", "pcm_s16le", "-ac", "1", "-ar", "22050",
        "-f", "matroska", "pipe:1",
    ]
    return StreamingResponse(
        _stream_yt_av_cached(v, yt_cmd_base, ff_base_args, start=start, chunk_size=32768),
        media_type="video/x-matroska",
    )


def _ascii_clean(s: str) -> str:
    """Replace all Unicode punctuation/arrows unsupported by LVGL Montserrat with clean ASCII."""
    if not s:
        return ""
    repl = {
        "\u2192": " -> ",  # →
        "\u2190": " <- ",  # ←
        "\u2194": " <-> ", # ↔
        "\u21d2": " => ",  # ⇒
        "\u2014": " - ",   # —
        "\u2013": " - ",   # –
        "\u2212": "-",     # −
        "\u2018": "'",
        "\u2019": "'",
        "\u201c": '"',
        "\u201d": '"',
        "\u2026": "...",
        "\u00a0": " ",
        "\u2022": "-",
        "\u00b7": "-",
        "\u25aa": "-",
        "\u00d7": "x",
        "\u00f7": "/",
        "\u2264": "<=",
        "\u2265": ">=",
        "\u2260": "!=",
        "\u00b1": "+/-",
    }
    for k, v in repl.items():
        s = s.replace(k, v)
    # Strip any remaining non-ASCII char so LVGL Montserrat NEVER renders a missing-glyph box
    s = re.sub(r"[^\x20-\x7E]+", " ", s)
    return re.sub(r"\s+", " ", s).strip()


def _build_kka_video_query(title: str, level: str) -> str:
    clean = re.sub(r"^(Bab\s+\w+\s*[\w-]*\s*:\s*)", "", title or "", flags=re.IGNORECASE)
    clean = re.sub(r"\([^)]*\)", "", clean)
    clean = re.sub(r"[—–\-:|]+", " ", clean)
    clean = re.sub(r"\s+", " ", clean).strip()
    words = clean.split()[:6]
    jenjang = (level or "SMA").split("-")[0]
    return f"Koding Kecerdasan Artifisial {' '.join(words)} {jenjang}".strip()


@router.get("/kka/materials")
async def list_kka_materials(
    level: str = Query("SMA-10", description="Jenjang siswa, misalnya SD-5, SMP-8, SMA-10"),
    limit: int = Query(6, ge=1, le=12),
):
    clean_level = level.strip().upper()
    items = [
        {
            **lesson.payload(),
            "level": clean_level,
            "pages": list(lesson.paragraphs),
            "video_query": _build_kka_video_query(lesson.title, clean_level),
        }
        for lesson in textbook_lessons(clean_level)[:limit]
    ]
    return {
        "subject": "Koding dan Kecerdasan Artifisial",
        "source": "Ringkasan NARA dari buku siswa dan modul Bimtek guru Kemendikdasmen",
        "level": clean_level,
        "count": len(items),
        "materials": items,
    }


@router.get("/kka/explain")
async def explain_kka_page(
    title: str = Query("", max_length=120),
    text: str = Query(..., min_length=5, max_length=600),
):
    """Jelaskan ulang halaman materi KKA dengan bahasa santai untuk siswa."""
    clean = re.sub(r"\s+", " ", text).strip()
    short_title = (title or "Materi KKA")[:48]
    # Ringkasan ramah siswa yang selalu cepat & tidak tergantung quota API eksternal
    first_sent = re.split(r"(?<=[.!?])\s+", clean)[0]
    explanation = (
        f"Inti dari {short_title}: {first_sent} "
        "Tips KKA: coba hubungkan konsep ini dengan contoh aplikasi nyata di HP atau langsung praktik di menu Coding Lab!"
    )
    return {"title": short_title, "explanation": explanation[:280]}


_MATERI_DIR = Path(os.getenv("NARA_MATERI_DIR") or Path(__file__).resolve().parents[3] / "materi")
_BOOK_CACHE_DIR = "/tmp/nara_book_cache"

# Official Kemendikdasmen KKA PDF textbooks mapped by education level
_KKA_BOOK_PDFS: dict[str, str] = {
    "SD-5": "KELAS 5 SD.pdf",
    "SD-6": "KELAS 5 SD.pdf",
    "SMP-7": "SMP KELAS 7.pdf",
    "SMP-8": "SMP KELAS 8.pdf",
    "SMP-9": "SMP KELAS 9.pdf",
    "SMA-10": "KELAS 10 SMA.pdf",
    "SMA-11": "KELAS 11 SMA.pdf",
    "SMA-12": "KELAS 3 SMA-SMK.pdf",
    "SMK-10": "KELAS 10 SMA-SMK.pdf",
    "SMK-11": "KELAS 11 SMA-SMK.pdf",
    "SMK-12": "KELAS 3 SMA-SMK.pdf",
}

# Verified starting PDF page numbers for chapters in KELAS 10 SMA.pdf (Kemendikdasmen 2025)
_SMA10_CHAPTER_PAGES = [13, 18, 23, 14, 45, 97, 155, 207]


def _resolve_book_pdf(level: str) -> str | None:
    clean = (level or "SMA-10").strip().upper()
    fname = _KKA_BOOK_PDFS.get(clean)
    if not fname:
        prefix = clean.split("-")[0]
        for k, v in _KKA_BOOK_PDFS.items():
            if k.startswith(prefix):
                fname = v
                break
    if not fname:
        fname = "KELAS 10 SMA.pdf"
    path = os.path.join(_MATERI_DIR, fname)
    return path if os.path.isfile(path) else None


def _compute_book_pdf_page(level: str, chapter: int, page: int) -> int:
    clean = (level or "SMA-10").strip().upper()
    p_offset = max(0, page - 1)
    if clean == "SMA-10":
        base = _SMA10_CHAPTER_PAGES[chapter % len(_SMA10_CHAPTER_PAGES)]
        return base + p_offset
    # General offset for other official Kemendikdasmen PDFs (skip front matter ~page 10)
    return 10 + (chapter * 12) + p_offset


async def _extract_chapter_illustration(pdf_path: str, start_page: int, end_page: int, pick_idx: int) -> str | None:
    """Extract ONLY real standalone color illustrations (diagrams/photos, NOT full A4 text pages) via pdfimages."""
    img_dir = os.path.join(_BOOK_CACHE_DIR, "imgs")
    os.makedirs(img_dir, exist_ok=True)
    slug = re.sub(r"[^a-zA-Z0-9]+", "_", os.path.basename(pdf_path))
    ch_dir = os.path.join(img_dir, f"{slug}_{start_page}_{end_page}")
    done_marker = os.path.join(ch_dir, ".done")

    pdfimages = _find_bin("pdfimages")
    if not pdfimages:
        return None

    if not os.path.isfile(done_marker):
        os.makedirs(ch_dir, exist_ok=True)
        # First inspect image list to identify real color illustrations (skip smask, gray shadows, tiny icons)
        list_proc = await asyncio.create_subprocess_exec(
            pdfimages, "-list", "-f", str(start_page), "-l", str(end_page), pdf_path,
            stdout=asyncio.subprocess.PIPE,
            stderr=asyncio.subprocess.DEVNULL,
        )
        list_out, _ = await asyncio.wait_for(list_proc.communicate(), timeout=15.0)
        valid_nums: set[int] = set()
        seen_sigs: set[tuple[int, int, str]] = set()
        for line in list_out.decode(errors="ignore").splitlines():
            parts = line.split()
            if len(parts) < 14 or parts[2] != "image":
                continue
            try:
                num = int(parts[1])
                w = int(parts[3])
                h = int(parts[4])
                color = parts[5].lower()
                size_str = parts[13]
            except ValueError:
                continue
            # Keep only real color illustrations (not grayscale shadows, not tiny icons, not ultra-wide banners)
            if color not in ("rgb", "cmyk", "icc"):
                continue
            if w < 130 or h < 100:
                continue
            aspect = max(w / h, h / w)
            if aspect > 2.6:
                continue
            sig = (w, h, size_str)
            if sig in seen_sigs:
                continue
            seen_sigs.add(sig)
            valid_nums.add(num)

        # Extract PNGs for this chapter range
        prefix = os.path.join(ch_dir, "img")
        ext_proc = await asyncio.create_subprocess_exec(
            pdfimages, "-png", "-f", str(start_page), "-l", str(end_page), pdf_path, prefix,
            stdout=asyncio.subprocess.DEVNULL,
            stderr=asyncio.subprocess.DEVNULL,
        )
        await asyncio.wait_for(ext_proc.wait(), timeout=20.0)

        # Keep only the validated standalone color illustrations
        for fn in sorted(os.listdir(ch_dir)):
            if not fn.endswith(".png"):
                continue
            m = re.search(r"-(\d+)\.png$", fn)
            full_p = os.path.join(ch_dir, fn)
            if not m or int(m.group(1)) not in valid_nums:
                try:
                    os.remove(full_p)
                except OSError:
                    pass
        with open(done_marker, "w") as f:
            f.write("ok")

    imgs = sorted(
        os.path.join(ch_dir, fn)
        for fn in os.listdir(ch_dir)
        if fn.endswith(".png")
    )
    if not imgs:
        return None
    return imgs[pick_idx % len(imgs)]


@router.get("/kka/illustration")
async def get_kka_book_illustration(
    material_id: int | None = Query(None, ge=1),
    level: str = Query("SMA-10"),
    chapter: int = Query(0, ge=0, le=20),
    page: int = Query(1, ge=1, le=20),
    w: int = Query(134, ge=64, le=480),
    h: int = Query(124, ge=64, le=320),
    format: str = Query("rgb565", pattern="^(rgb565|jpg)$"),
):
    """Ekstrak gambar ilustrasi asli (bukan foto halaman penuh) dari buku PDF resmi KKA Kemendikdasmen."""
    if material_id is not None:
        lesson = textbook_lesson(material_id)
        if not lesson:
            raise HTTPException(status_code=404, detail="Materi buku tidak ditemukan")
        pdf_path = str(_MATERI_DIR / lesson.book.file)
        start_page, end_page = lesson.pdf_start, lesson.pdf_end
    else:
        pdf_path = _resolve_book_pdf(level)
        start_page = _compute_book_pdf_page(level, chapter, 1)
        end_page = start_page + 25
    if not pdf_path or not os.path.isfile(pdf_path):
        raise HTTPException(status_code=404, detail="Buku PDF KKA tidak ditemukan di server")
    ffmpeg = _find_bin("ffmpeg")
    if not ffmpeg:
        raise HTTPException(status_code=503, detail="ffmpeg tidak ditemukan di server")

    img_path = await _extract_chapter_illustration(pdf_path, start_page, end_page, page - 1)
    if not img_path:
        # Return 404 so client gracefully keeps crisp native LVGL textbook diagram
        raise HTTPException(status_code=404, detail="Tidak ada gambar ilustrasi terpisah di bab ini")

    # Fit pure illustration cleanly inside w x h with crisp scaling
    vf = f"scale={w}:{h}:flags=lanczos:force_original_aspect_ratio=decrease,pad={w}:{h}:(ow-iw)/2:(oh-ih)/2:white,unsharp=3:3:0.5:3:3:0.0"

    if format == "jpg":
        cmd = [ffmpeg, "-hide_banner", "-loglevel", "error", "-i", img_path, "-vf", vf, "-q:v", "4", "-f", "image2pipe", "-vcodec", "mjpeg", "pipe:1"]
        media_type = "image/jpeg"
    else:
        cmd = [ffmpeg, "-hide_banner", "-loglevel", "error", "-i", img_path, "-vf", vf, "-pix_fmt", "rgb565le", "-f", "rawvideo", "pipe:1"]
        media_type = "application/octet-stream"

    proc = await asyncio.create_subprocess_exec(
        *cmd,
        stdout=asyncio.subprocess.PIPE,
        stderr=asyncio.subprocess.DEVNULL,
    )
    data, _ = await asyncio.wait_for(proc.communicate(), timeout=10.0)
    if proc.returncode != 0 or not data:
        raise HTTPException(status_code=502, detail="Gagal konversi gambar ilustrasi buku")
    return Response(content=data, media_type=media_type)


@router.get("/kka/questions")
async def list_kka_questions(
    level: str = Query("SMA-10", description="Jenjang KKA: SMA-10, SMA-11, SMA-12, SMK-10, SMK-11"),
    limit: int = Query(10, ge=1, le=20),
    session: AsyncSession = Depends(get_session),
):
    """Ambil soal-soal resmi KKA pilihan ganda langsung dari database buku/modul Kemendikdasmen."""
    clean_level = (level or "SMA-10").strip().upper()
    rows = (
        await session.execute(
            select(Question)
            .join(Material, Question.material_id == Material.id)
            .where(
                Material.education_level == clean_level,
                Question.is_active == True,
                Question.question_type == QuestionType.MULTIPLE_CHOICE,
            )
        )
    ).scalars().all()

    if not rows:
        # Fallback to any active KKA multiple-choice questions
        rows = (
            await session.execute(
                select(Question)
                .where(
                    Question.is_active == True,
                    Question.question_type == QuestionType.MULTIPLE_CHOICE,
                )
            )
        ).scalars().all()

    items = []
    for q in rows:
        opts = q.options if isinstance(q.options, dict) else {}
        letters = ["A", "B", "C", "D"]
        opt_list = []
        for l in letters:
            val = opts.get(l) or opts.get(l.lower()) or ""
            clean_val = re.sub(r"^[A-Da-d]\.\s*", "", _ascii_clean(str(val)))
            opt_list.append(clean_val[:96])
        if not all(len(o) > 0 for o in opt_list):
            continue
        ans_letter = (q.correct_answer or "A").strip().upper()[:1]
        correct_idx = letters.index(ans_letter) if ans_letter in letters else 0
        items.append(
            {
                "id": q.id,
                "question": _ascii_clean(q.question_text)[:200],
                "options": opt_list,
                "correct_idx": correct_idx,
                "explanation": _ascii_clean(q.explanation or "Pelajari kembali konsep KKA ini di menu Belajar.")[:160],
            }
        )

    random.shuffle(items)
    picked = items[:limit]
    return {
        "level": clean_level,
        "count": len(picked),
        "questions": picked,
    }


@router.get("/tts")
async def synthesize_female_tts(
    text: str = Query(..., min_length=1, max_length=400, description="Teks Bahasa Indonesia untuk dibacakan suara cewek NARA"),
    voice: str = Query("bella", max_length=32, description="Voice ElevenLabs (default: bella - cewek ekspresif)"),
):
    """Sintesis suara cewek NARA: ElevenLabs Multilingual v2 (prioritas utama) -> fallback Edge-TTS -> gTTS."""
    clean = _ascii_clean(text)

    # 1. Prioritas utama: ElevenLabs Multilingual v2 (dengan auto-rotasi key di provider.py)
    try:
        from app.ai.provider import _elevenlabs_tts

        audio_bytes = await _elevenlabs_tts(clean, voice=voice)
        if audio_bytes and len(audio_bytes) > 512:
            return Response(
                content=audio_bytes,
                media_type="audio/mpeg",
                headers={"X-TTS-Provider": "elevenlabs"},
            )
    except Exception as exc:
        logger.warning("ElevenLabs TTS fallback ke edge-tts: %s", exc)

    # 2. Fallback 1: Microsoft Edge Neural TTS (id-ID-GadisNeural)
    try:
        import edge_tts

        comm = edge_tts.Communicate(clean, voice="id-ID-GadisNeural", rate="+4%")
        audio = bytearray()
        async for chunk in comm.stream():
            if chunk["type"] == "audio":
                audio.extend(chunk["data"])
        if audio:
            return Response(
                content=bytes(audio),
                media_type="audio/mpeg",
                headers={"X-TTS-Provider": "edge-tts"},
            )
    except Exception as exc:
        logger.warning("edge-tts fallback ke gTTS: %s", exc)

    # 3. Fallback 2: gTTS
    try:
        import io
        from gtts import gTTS

        buf = io.BytesIO()
        gTTS(text=clean, lang="id").write_to_fp(buf)
        return Response(
            content=buf.getvalue(),
            media_type="audio/mpeg",
            headers={"X-TTS-Provider": "gtts"},
        )
    except Exception as exc:
        raise HTTPException(status_code=502, detail=f"TTS gagal: {exc}")


@router.get("/voice/ask")
async def voice_ai_ask(
    q: str = Query(..., min_length=2, max_length=240),
    level: str = Query("SMA-10"),
):
    """Tanya langsung ke AI Tutor NARA (KKA Kemendikdasmen) dengan fallback pintar jika offline."""
    clean_q = _ascii_clean(q)
    try:
        from app.ai.provider import chat as ai_chat

        ans = await asyncio.wait_for(
            ai_chat(
                messages=[
                    {
                        "role": "system",
                        "content": (
                            f"Kamu adalah NARA, asisten tutor cewek ramah untuk mata pelajaran KKA "
                            f"(Koding dan Kecerdasan Artifisial) jenjang {level}. "
                            "Jawab dalam Bahasa Indonesia santai, jelas, maksimal 2 kalimat pendek (maks 180 karakter) "
                            "tanpa markdown atau emoji."
                        ),
                    },
                    {"role": "user", "content": clean_q},
                ],
                max_tokens=120,
            ),
            timeout=10.0,
        )
        if ans and ans.strip():
            return {"question": clean_q, "answer": _ascii_clean(ans)[:220], "source": "ai"}
    except Exception as exc:
        logger.warning("Voice AI LLM fallback: %s", exc)

    # Smart KKA fallback answers
    ql = clean_q.lower()
    if "python" in ql or "koding" in ql or "coding" in ql:
        fb = "Python adalah bahasa pemrograman populer di KKA karena sintaksnya ringkas, mudah dibaca, dan kuat untuk AI serta analisis data."
    elif "algoritma" in ql or "flowchart" in ql:
        fb = "Algoritma adalah urutan langkah logis menyelesaikan masalah, sedangkan flowchart menggambarkannya dalam bentuk diagram alir."
    elif "prompt" in ql:
        fb = "Prompt engineering adalah cara menyusun instruksi yang jelas, spesifik, dan berkonteks agar AI memberi jawaban akurat."
    elif "etika" in ql or "deepfake" in ql or "hak cipta" in ql:
        fb = "Etika KA menekankan penggunaan AI yang jujur, menghargai hak cipta, memverifikasi fakta, dan menjaga privasi data pribadi."
    elif "dekomposisi" in ql or "komputasional" in ql:
        fb = "Berpikir komputasional terdiri dari 4 pilar: dekomposisi, pengenalan pola, abstraksi, dan perancangan algoritma."
    else:
        fb = f"Pertanyaan bagus tentang {clean_q[:40]}! Di KKA {level}, pahami konsep dasarnya dulu lalu coba langsung di menu Coding Lab."
    return {"question": clean_q, "answer": _ascii_clean(fb)[:220], "source": "kka-local"}


@router.get("/kka/coding")
async def list_kka_coding_challenges(
    level: str = Query("SMA-10"),
):
    """Daftar tantangan Coding Lab KKA (mode ARRANGE & FILL) sesuai latihan resmi KKA."""
    challenges = [
        {
            "mode": "fill",
            "title": "Cetak Hello, World! di Python",
            "template": ["pesan = 'Hello, World!'", "___(pesan)"],
            "blocks": ["print", "len", "input", "type"],
            "slots": 1,
            "expected": "Hello, World!",
            "explanation": "Gunakan print(pesan) untuk menampilkan teks ke layar.",
        },
        {
            "mode": "arrange",
            "title": "Penjumlahan Dua Angka -> cetak 8",
            "template": [],
            "blocks": ["print(a + b)", "a = 5", "b = 3", "print(a - b)"],
            "slots": 3,
            "expected": "8",
            "explanation": "Definisikan a = 5 dan b = 3 dulu, lalu print(a + b).",
        },
        {
            "mode": "arrange",
            "title": "Cek Bilangan Ganjil (n = 7)",
            "template": [],
            "blocks": ["    print('Ganjil')", "n = 7", "if n % 2 != 0:", "    print('Genap')"],
            "slots": 3,
            "expected": "Ganjil",
            "explanation": "n % 2 != 0 bernilai True untuk 7, sehingga mencetak Ganjil.",
        },
        {
            "mode": "fill",
            "title": "Loop mencetak 0, 1, 2",
            "template": ["for i in ___(3):", "    ___(i)"],
            "blocks": ["range", "print", "len", "while"],
            "slots": 2,
            "expected": "0\n1\n2",
            "explanation": "range(3) menghasilkan 0, 1, 2 lalu print(i) mencetak tiap angka.",
        },
        {
            "mode": "arrange",
            "title": "Kalkulator Sederhana -> cetak 15",
            "template": [],
            "blocks": ["print(x * y)", "x = 5", "y = 3", "print(x + y)"],
            "slots": 3,
            "expected": "15",
            "explanation": "Isi x = 5 dan y = 3, lalu kalikan dengan x * y = 15.",
        },
        {
            "mode": "fill",
            "title": "Hitung jumlah data sensor -> 4",
            "template": ["data = [12, 18, 25, 30]", "n = ___(data)", "___(n)"],
            "blocks": ["len", "print", "sum", "max"],
            "slots": 2,
            "expected": "4",
            "explanation": "len(data) menghitung banyaknya elemen list, lalu print(n).",
        },
        {
            "mode": "fill",
            "title": "Urutkan list angka (Sorting)",
            "template": ["angka = [5, 1, 8, 2]", "hasil = ___(angka)", "___(hasil)"],
            "blocks": ["sorted", "print", "len", "sum"],
            "slots": 2,
            "expected": "[1, 2, 5, 8]",
            "explanation": "sorted(angka) mengurutkan list dari kecil ke besar.",
        },
        {
            "mode": "arrange",
            "title": "Percabangan Cek Nilai Lulus",
            "template": [],
            "blocks": ["    print('Lulus')", "nilai = 85", "if nilai >= 75:", "    print('Ulang')"],
            "slots": 3,
            "expected": "Lulus",
            "explanation": "nilai = 85 memenuhi syarat >= 75 sehingga mencetak Lulus.",
        },
    ]
    return {"level": level, "count": len(challenges), "challenges": challenges}
