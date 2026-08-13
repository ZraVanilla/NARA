"""YouTube search helper — cari video YouTube sesuai topik, hasil berbahasa Indonesia."""
import json
import re

import httpx

from app.core.logging import get_logger

logger = get_logger(__name__)

SEARCH_URL = "https://www.youtube.com/results"
WATCH_URL = "https://www.youtube.com/watch"
_HEADERS = {
    "User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                  "(KHTML, like Gecko) Chrome/124.0 Safari/537.36",
    "Accept-Language": "id-ID,id;q=0.9",
}


def _extract_videos(text: str, limit: int = 5) -> list[dict]:
    """Parse ytInitialData dari HTML hasil pencarian YouTube."""
    videos = []
    m = re.search(r"var ytInitialData\s*=\s*(\{.*?\});", text, re.DOTALL)
    if not m:
        return videos
    try:
        data = json.loads(m.group(1))
    except Exception as e:
        logger.warning("ytInitialData parse error: %s", e)
        return videos

    contents = (
        data.get("contents", {})
        .get("twoColumnSearchResultsRenderer", {})
        .get("primaryContents", {})
        .get("sectionListRenderer", {})
        .get("contents", [])
    )
    for section in contents:
        for renderer in section.get("itemSectionRenderer", {}).get("contents", []):
            v = renderer.get("videoRenderer")
            if not v:
                continue
            vid = v.get("videoId")
            if not vid:
                continue
            title = "".join(
                r.get("text", "") for r in v.get("title", {}).get("runs", [])
            )
            if not title:
                title = v.get("title", {}).get("simpleText", "")
            channel = "".join(
                r.get("text", "") for r in v.get("ownerText", {}).get("runs", [])
            )
            videos.append({
                "video_id": vid,
                "title": title,
                "channel": channel,
                "url": f"{WATCH_URL}?v={vid}",
                "embed_url": f"https://www.youtube.com/embed/{vid}",
            })
            if len(videos) >= limit:
                return videos
    return videos


async def search_youtube(query: str, limit: int = 3) -> list[dict]:
    """Cari video di YouTube dengan query bahasa Indonesia, kembalikan daftar video."""
    async with httpx.AsyncClient(timeout=25.0, headers=_HEADERS) as client:
        resp = await client.get(SEARCH_URL, params={"search_query": query, "hl": "id"})
        resp.raise_for_status()
        return _extract_videos(resp.text, limit)


async def build_search_query(topic: str, education_level: str = "SD") -> str:
    """Ubah topik soal menjadi query pencarian YouTube berbahasa Indonesia."""
    topic = (topic or "").strip()
    if not topic:
        return "informatika"
    try:
        from app.ai.provider import chat
        prompt = (
            f"Topik materi: {topic}\n"
            f"Jenjang siswa: {education_level}\n"
            f"Buat satu kalimat kueri pencarian YouTube singkat (maksimal 6 kata) "
            f"dalam bahasa Indonesia yang paling cocok untuk mencari video edukasi "
            f"tentang topik tersebut. Jawab HANYA kuerinya, tanpa tanda kutip atau penjelasan."
        )
        q = (await chat([{"role": "user", "content": prompt}], education_level=education_level,
                        max_tokens=40, temperature=0.2)).strip()
        q = q.strip('"').strip("'").strip()
        if q and len(q) <= 80:
            return q
    except Exception as e:
        logger.warning("AI query fallback: %s", e)
    return topic
