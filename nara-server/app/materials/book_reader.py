"""Authenticated, page-by-page access to the project’s original book PDFs."""

import asyncio
import os
import re
import subprocess
from functools import lru_cache
from pathlib import Path

from fastapi import APIRouter, Depends, HTTPException, Response

from app.auth.dependencies import get_current_user_dependency
from app.materials.book_catalog import (
    SD5, SD3_MODULE, SD4_MODULE, SMA10, SMA11, SMK1, SMK2, SMK3, SMP1, SMP2, SMP3, Book,
)

router = APIRouter(
    prefix="/api/v1/books", tags=["books"], dependencies=[Depends(get_current_user_dependency)],
)

BOOKS: dict[str, tuple[Book, tuple[str, ...]]] = {
    "sd-5": (SD5, ("SD",)),
    "sma-10": (SMA10, ("SMA",)),
    "sma-11": (SMA11, ("SMA",)),
    "sd-modul-3": (SD3_MODULE, ("SD",)),
    "sd-modul-4": (SD4_MODULE, ("SD",)),
    "smp-modul-1": (SMP1, ("SMP",)),
    "smp-modul-2": (SMP2, ("SMP",)),
    "smp-modul-3": (SMP3, ("SMP",)),
    "sma-smk-modul-1": (SMK1, ("SMA", "SMK")),
    "sma-smk-modul-2": (SMK2, ("SMA", "SMK")),
    "sma-smk-modul-3": (SMK3, ("SMA", "SMK")),
}


def book_folder() -> Path:
    return Path(os.getenv("NARA_MATERI_DIR") or Path(__file__).resolve().parents[3] / "materi")


def _run_pdf_tool(command: list[str]) -> bytes:
    try:
        return subprocess.run(command, check=True, capture_output=True, timeout=12).stdout
    except FileNotFoundError as exc:
        raise HTTPException(503, "Pembaca PDF belum tersedia di server.") from exc
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as exc:
        raise HTTPException(503, "Berkas buku sedang tidak bisa dibaca.") from exc


@lru_cache(maxsize=32)
def _page_count(path: Path, version: int) -> int:
    # The modification time in the cache key invalidates metadata when a PDF is replaced.
    info = _run_pdf_tool(["pdfinfo", str(path)])
    match = re.search(rb"^Pages:\s+(\d+)\s*$", info, re.MULTILINE)
    if not match or int(match[1]) < 1:
        raise HTTPException(503, "Jumlah halaman buku tidak tersedia.")
    return int(match[1])


@lru_cache(maxsize=32)
def _render_page(path: Path, version: int, page: int, width: int) -> bytes:
    return _run_pdf_tool([
        "pdftoppm", "-f", str(page), "-l", str(page), "-singlefile",
        "-scale-to-x", str(width), "-scale-to-y", "-1", "-jpeg", str(path),
    ])


@router.get("")
async def list_books():
    folder = book_folder()
    return {
        "books": [
            {
                "id": key,
                "title": book.title,
                "label": book.label,
                "kind": book.kind,
                "publisher": book.publisher,
                "year": 2025,
                "levels": levels,
                "source_url": book.url,
            }
            for key, (book, levels) in BOOKS.items()
            if (folder / book.file).is_file()
        ],
    }


def _stored_book(book_id: str) -> tuple[Path, int]:
    entry = BOOKS.get(book_id)
    if not entry:
        raise HTTPException(404, "Buku tidak ditemukan.")
    path = book_folder() / entry[0].file
    try:
        version = path.stat().st_mtime_ns
    except FileNotFoundError as exc:
        raise HTTPException(404, "Berkas buku belum tersedia.") from exc
    if not path.is_file():
        raise HTTPException(404, "Berkas buku belum tersedia.")
    return path, version


@router.get("/{book_id}")
async def book_details(book_id: str):
    path, version = _stored_book(book_id)
    return {"page_count": await asyncio.to_thread(_page_count, path, version)}


def _book_page(book_id: str, page: int, cover: bool) -> bytes:
    path, version = _stored_book(book_id)
    if not 1 <= page <= _page_count(path, version) or (cover and page != 1):
        raise HTTPException(404, "Halaman buku tidak ditemukan.")
    return _render_page(path, version, page, 280 if cover else 1400)


@router.get("/{book_id}/pages/{page}")
async def book_page(book_id: str, page: int, cover: bool = False):
    data = await asyncio.to_thread(_book_page, book_id, page, cover)
    return Response(data, media_type="image/jpeg", headers={
        "Cache-Control": "private, max-age=3600",
        "Vary": "Authorization",
    })
