#!/usr/bin/env python3
"""Extract & build structured NARA curriculum materials from PDFs/DOCX in materi/.

Outputs clean, readable materials to nara-server/seeds/materials.json,
preserving curated baseline modules and adding chapter-level materials from
official Kemendikdasmen KKA textbooks and modules.
"""

from __future__ import annotations

import json
import re
import subprocess
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent.parent
MATERI_DIR = ROOT / "materi"
SEEDS_PATH = ROOT / "nara-server" / "seeds" / "materials.json"


def clean_pdf_text(raw: str) -> str:
    """Normalize pdftotext output into clean Indonesian paragraphs."""
    # Fix common broken ligatures from Kemendikdasmen PDF fonts
    replacements = {
        "\x0c": "\n\n",
        "Artiŕsial": "Artifisial",
        "Arti sial": "Artifisial",
        "arti sial": "artifisial",
        "Klasifi kasi": "Klasifikasi",
        "klasifi kasi": "klasifikasi",
        "Pro l ": "Profil ",
        "pro l ": "profil ",
        "identifi kasi": "identifikasi",
        "Identifi kasi": "Identifikasi",
        "spesifi k": "spesifik",
        "modi kasi": "modifikasi",
        "veri kasi": "verifikasi",
        "efekti vitas": "efektivitas",
        "Kumputasional": "Komputasional",
        "\u00ad": "",  # soft hyphen
        "\ufeff": "",
    }
    text = raw
    for src, dst in replacements.items():
        text = text.replace(src, dst)

    lines = []
    for line in text.splitlines():
        s = re.sub(r"\s+", " ", line).strip()
        if not s:
            lines.append("")
            continue
        # Skip standalone page numbers, running headers/footers, or symbol noise
        if re.fullmatch(r"\d{1,3}", s):
            continue
        if re.fullmatch(r"[ivxlcdm]+", s, re.IGNORECASE) and len(s) <= 5:
            continue
        if s.startswith(("Koding dan Kecerdasan Artifisial untuk ", "Bab ", "Gambar ", "Tabel ")) and len(s) < 65:
            continue
        if len(s) <= 2 and not s.isalnum():
            continue
        lines.append(s)

    # Merge wrapped lines into paragraphs
    paragraphs: list[str] = []
    buf: list[str] = []
    for line in lines:
        if not line:
            if buf:
                paragraphs.append(" ".join(buf))
                buf = []
        else:
            # Start new paragraph on numbered/bulleted items or section headings
            if buf and re.match(r"^([A-F]\.|[0-9]+\.|[-•])\s+", line):
                paragraphs.append(" ".join(buf))
                buf = [line]
            else:
                buf.append(line)
    if buf:
        paragraphs.append(" ".join(buf))

    # Filter very noisy/short fragments and deduplicate consecutive lines
    cleaned: list[str] = []
    for p in paragraphs:
        p = re.sub(r"\s+([.,;:!?])", r"\1", p).strip()
        if len(p) < 25:
            continue
        if cleaned and cleaned[-1] == p:
            continue
        cleaned.append(p)

    return "\n\n".join(cleaned)


def extract_pdf_range(pdf_name: str, start_page: int, end_page: int, max_chars: int = 4200) -> str:
    """Extract and clean a page range from a PDF in materi/."""
    pdf_path = MATERI_DIR / pdf_name
    if not pdf_path.exists():
        raise FileNotFoundError(f"PDF not found: {pdf_path}")
    proc = subprocess.run(
        ["pdftotext", "-f", str(start_page), "-l", str(end_page), str(pdf_path), "-"],
        capture_output=True,
        text=True,
        check=True,
    )
    cleaned = clean_pdf_text(proc.stdout)
    if len(cleaned) <= max_chars:
        return cleaned

    # Trim gracefully on paragraph boundary
    out_parts: list[str] = []
    total = 0
    for para in cleaned.split("\n\n"):
        if total + len(para) + 2 > max_chars and out_parts:
            break
        out_parts.append(para)
        total += len(para) + 2
    return "\n\n".join(out_parts)


# Chapter definitions mapped to official PDFs (PDF page numbers = book page + offset)
CHAPTER_SPECS: list[dict[str, Any]] = [
    # --- SD Kelas 1-4 (Modul Bimtek KKA Jenjang SD 2025) ---
    {
        "title": "Modul SD-1: Pengenalan Koding & Kecerdasan Artifisial pada Kurikulum",
        "subject": "informatika",
        "education_level": "SD-1",
        "grade": 1,
        "mode": "belajar",
        "pdf": "KELAS 1 SD.pdf",
        "pages": (5, 30),
        "summary": "Pengenalan dasar mata pelajaran Koding dan Kecerdasan Artifisial (KKA), tujuan belajar, serta literasi digital sejak dini untuk jenjang SD.",
        "keywords": "SD-1,koding dasar,pengenalan KA,literasi digital,kurikulum",
    },
    {
        "title": "Modul SD-2: Berpikir Komputasional sebagai Dasar Koding",
        "subject": "informatika",
        "education_level": "SD-2",
        "grade": 2,
        "mode": "belajar",
        "pdf": "KELAS 2 SD.pdf",
        "pages": (5, 28),
        "summary": "Belajar dekomposisi, pengenalan pola, abstraksi, dan menyusun langkah algoritma sederhana dalam kehidupan sehari-hari.",
        "keywords": "SD-2,berpikir komputasional,dekomposisi,pola,algoritma sederhana",
    },
    {
        "title": "Modul SD-3: Konsep Dasar Kecerdasan Artifisial",
        "subject": "informatika",
        "education_level": "SD-3",
        "grade": 3,
        "mode": "belajar",
        "pdf": "KELAS 3 SD.pdf",
        "pages": (5, 42),
        "summary": "Memahami apa itu Kecerdasan Artifisial, perbedaan mesin cerdas dan mesin biasa, cara kerja sensor, serta contoh KA di sekitar kita.",
        "keywords": "SD-3,konsep dasar KA,mesin cerdas,sensor,kecerdasan artifisial",
    },
    {
        "title": "Modul SD-4: Pemanfaatan Kecerdasan Artifisial secara Bijak",
        "subject": "informatika",
        "education_level": "SD-4",
        "grade": 4,
        "mode": "belajar",
        "pdf": "KELAS 4 SD.pdf",
        "pages": (5, 34),
        "summary": "Cara memanfaatkan aplikasi Kecerdasan Artifisial untuk membantu belajar secara aman, kreatif, dan bertanggung jawab.",
        "keywords": "SD-4,pemanfaatan KA,etika digital,belajar dengan KA,keamanan",
    },
    # --- SD Kelas 5 (KELAS 5 SD.pdf, offset ~12 pages) ---
    {
        "title": "Bab 1 SD: Berpikir Komputasional — Menemukan Solusi",
        "subject": "informatika",
        "education_level": "SD-5",
        "grade": 5,
        "mode": "belajar",
        "pdf": "KELAS 5 SD.pdf",
        "pages": (13, 45),
        "summary": "Memahami masalah sehari-hari, memecahkan masalah secara sistematis, dan menuliskan instruksi logis terstruktur untuk kelas 5 SD.",
        "keywords": "berpikir komputasional,masalah sehari-hari,instruksi logis,algoritma,SD-5",
    },
    {
        "title": "Bab 2 SD: Mengenal Teknologi Digital & Keamanan Informasi",
        "subject": "informatika",
        "education_level": "SD-5",
        "grade": 5,
        "mode": "belajar",
        "pdf": "KELAS 5 SD.pdf",
        "pages": (65, 98),
        "summary": "Mengenal teknologi digital, perangkat keras & perangkat lunak komputer, serta cara menjaga keamanan informasi pribadi.",
        "keywords": "teknologi digital,perangkat keras,perangkat lunak,keamanan informasi,SD-5",
    },
    {
        "title": "Bab 3 SD: Kecerdasan Artifisial — Teman Baru di Dunia Digital",
        "subject": "informatika",
        "education_level": "SD-6",
        "grade": 6,
        "mode": "belajar",
        "pdf": "KELAS 5 SD.pdf",
        "pages": (105, 140),
        "summary": "Mengenal perbedaan penginderaan manusia dan komputer, mesin cerdas vs non-cerdas, dan manfaat KA dalam kehidupan sehari-hari.",
        "keywords": "kecerdasan artifisial,mesin cerdas,penginderaan,manfaat KA,SD-6",
    },
    {
        "title": "Bab 4 SD: Belajar Bersama KA — Klasifikasi & Data Input",
        "subject": "informatika",
        "education_level": "SD-6",
        "grade": 6,
        "mode": "belajar",
        "pdf": "KELAS 5 SD.pdf",
        "pages": (147, 182),
        "summary": "Memahami konsep klasifikasi sehari-hari, cara KA melakukan klasifikasi, dan pengaruh kualitas data input terhadap hasil klasifikasi.",
        "keywords": "klasifikasi,data input,machine learning dasar,kecerdasan artifisial,SD-6",
    },
    # --- SMP Kelas 7-9 (Modul PDF SMP) ---
    {
        "title": "Bab SMP 7: Pengantar Koding, Algoritma & Kecerdasan Artifisial",
        "subject": "informatika",
        "education_level": "SMP-7",
        "grade": 7,
        "mode": "belajar",
        "pdf": "SMP KELAS 7.pdf",
        "pages": (6, 28),
        "summary": "Materi lengkap Fase D SMP kelas 7 tentang berpikir komputasional, algoritma dasar, koding, dan pengenalan sistem KA.",
        "keywords": "SMP-7,algoritma,koding,berpikir komputasional,pengantar KA",
    },
    {
        "title": "Bab SMP 8: Literasi Algoritma, Data & Konten Digital",
        "subject": "informatika",
        "education_level": "SMP-8",
        "grade": 8,
        "mode": "belajar",
        "pdf": "SMP KELAS 8.pdf",
        "pages": (5, 22),
        "summary": "Materi lengkap SMP kelas 8 tentang literasi algoritma, pengolahan & pembersihan data, serta produksi konten digital yang etis.",
        "keywords": "SMP-8,literasi algoritma,pengolahan data,konten digital",
    },
    {
        "title": "Bab SMP 9: Etika, Risiko & Deepfake pada Kecerdasan Artifisial",
        "subject": "informatika",
        "education_level": "SMP-9",
        "grade": 9,
        "mode": "belajar",
        "pdf": "SMP KELAS 9.pdf",
        "pages": (5, 27),
        "summary": "Materi lengkap SMP kelas 9 tentang KA generatif, kualitas dataset, etika, bias, privasi, dan mengenali manipulasi deepfake.",
        "keywords": "SMP-9,etika KA,risiko KA,deepfake,KA generatif,dataset",
    },
    # --- SMA Kelas 10 (KELAS 10 SMA.pdf, offset ~16 pages) ---
    {
        "title": "Bab 1 SMA-10: Berpikir Komputasional & Integrasi KA",
        "subject": "informatika",
        "education_level": "SMA-10",
        "grade": 10,
        "mode": "belajar",
        "pdf": "KELAS 10 SMA.pdf",
        "pages": (17, 42),
        "summary": "Penerapan berpikir komputasional, analisis masalah, simulasi solusi, dan integrasi KA dalam pemecahan masalah.",
        "keywords": "SMA-10,berpikir komputasional,analisis masalah,simulasi,integrasi KA",
    },
    {
        "title": "Bab 2 SMA-10: Algoritma, Flowchart, Pemrograman Teks & Debugging",
        "subject": "informatika",
        "education_level": "SMA-10",
        "grade": 10,
        "mode": "belajar",
        "pdf": "KELAS 10 SMA.pdf",
        "pages": (45, 110),
        "summary": "Algoritma dasar, flowchart, pemrograman teks (Python), sintaks dasar, dan teknik analisis kesalahan (debugging).",
        "keywords": "SMA-10,algoritma,flowchart,pemrograman teks,sintaks,debugging",
    },
    {
        "title": "Bab 3 SMA-10: Literasi & Etika KA — Pola Citra, Suara & Karier",
        "subject": "informatika",
        "education_level": "SMA-10",
        "grade": 10,
        "mode": "belajar",
        "pdf": "KELAS 10 SMA.pdf",
        "pages": (121, 152),
        "summary": "Pengenalan pola citra & suara, profesi di bidang KA, keterampilan karier masa depan, dan dampak pemanfaatan KA.",
        "keywords": "SMA-10,pola citra,pola suara,profesi KA,dampak KA,etika",
    },
    {
        "title": "Bab 4 SMA-10: Prompt Engineering & Design Thinking pada KA",
        "subject": "informatika",
        "education_level": "SMA-10",
        "grade": 10,
        "mode": "belajar",
        "pdf": "KELAS 10 SMA.pdf",
        "pages": (159, 200),
        "summary": "Teknik prompt engineering, cara kerja KA generatif, mitigasi bias KA, dan perancangan sistem KA dengan Design Thinking.",
        "keywords": "SMA-10,prompt engineering,design thinking,bias KA,KA generatif",
    },
    {
        "title": "Bab 5 SMA-10: Kreativitas, Hak Cipta & Keamanan Konten Digital",
        "subject": "informatika",
        "education_level": "SMA-10",
        "grade": 10,
        "mode": "belajar",
        "pdf": "KELAS 10 SMA.pdf",
        "pages": (211, 245),
        "summary": "Konsep multimedia, hak cipta & lisensi digital, etika produksi konten, proses produksi, dan keamanan berbagi konten.",
        "keywords": "SMA-10,multimedia,hak cipta,lisensi digital,keamanan digital,konten",
    },
    {
        "title": "Bab 6 SMA-10: Pengelolaan Informasi Digital, Basis Data & SQL",
        "subject": "informatika",
        "education_level": "SMA-10",
        "grade": 10,
        "mode": "belajar",
        "pdf": "KELAS 10 SMA.pdf",
        "pages": (251, 295),
        "summary": "Pengenalan basis data, jenis basis data, basis data relasional, pengenalan SQL, dan pengolahan data dasar.",
        "keywords": "SMA-10,basis data,relasional,SQL,pengolahan data,informasi digital",
    },
    # --- SMA Kelas 11 (KELAS 11 SMA.pdf, offset ~14 pages) ---
    {
        "title": "Bab 1 SMA-11: Kreasi Konten Digital Kolaborasi Manusia & KA",
        "subject": "informatika",
        "education_level": "SMA-11",
        "grade": 11,
        "mode": "belajar",
        "pdf": "KELAS 11 SMA.pdf",
        "pages": (15, 42),
        "summary": "Memproduksi konten digital kolaboratif bersama perangkat KA dengan memperhatikan kualitas, etika, dan orisinalitas.",
        "keywords": "SMA-11,kreasi konten,kolaborasi manusia KA,etika konten",
    },
    {
        "title": "Bab 2 SMA-11: Dampak Kecerdasan Artifisial terhadap Ketenagakerjaan",
        "subject": "informatika",
        "education_level": "SMA-11",
        "grade": 11,
        "mode": "belajar",
        "pdf": "KELAS 11 SMA.pdf",
        "pages": (45, 78),
        "summary": "Analisis transformasi dunia kerja, otomatisasi vs augmentasi, dan kolaborasi manusia-mesin di era KA.",
        "keywords": "SMA-11,dampak KA,ketenagakerjaan,kolaborasi manusia mesin",
    },
    {
        "title": "Bab 3 SMA-11: Pemrograman Berorientasi Objek (OOP) dengan Python",
        "subject": "informatika",
        "education_level": "SMA-11",
        "grade": 11,
        "mode": "belajar",
        "pdf": "KELAS 11 SMA.pdf",
        "pages": (85, 145),
        "summary": "Konsep kelas, objek, atribut, metode, enkapsulasi, pewarisan, polimorfisme (overriding/overloading) dalam Python.",
        "keywords": "SMA-11,OOP,pemrograman berorientasi objek,Python,kelas,objek,pewarisan",
    },
    {
        "title": "Bab 4 SMA-11: Data Encoding & Integrasi Basis Data dalam Aplikasi",
        "subject": "informatika",
        "education_level": "SMA-11",
        "grade": 11,
        "mode": "belajar",
        "pdf": "KELAS 11 SMA.pdf",
        "pages": (155, 200),
        "summary": "Teknik data encoding (label encoding, one-hot encoding) dan integrasi basis data untuk aplikasi berbasis data & KA.",
        "keywords": "SMA-11,data encoding,label encoding,integrasi basis data,aplikasi",
    },
    {
        "title": "Bab 5 SMA-11: Dasar Machine Learning & Natural Language Processing",
        "subject": "informatika",
        "education_level": "SMA-11",
        "grade": 11,
        "mode": "belajar",
        "pdf": "KELAS 11 SMA.pdf",
        "pages": (205, 232),
        "summary": "Konsep fundamental Machine Learning (supervised/unsupervised, evaluasi model) serta pengolahan bahasa alami (NLP).",
        "keywords": "SMA-11,machine learning,NLP,natural language processing,model KA",
    },
    {
        "title": "Bab 6 SMA-12: Penyelesaian Masalah dengan Rekayasa Model KA",
        "subject": "informatika",
        "education_level": "SMA-12",
        "grade": 12,
        "mode": "belajar",
        "pdf": "KELAS 11 SMA.pdf",
        "pages": (235, 285),
        "summary": "Proses rekayasa (engineering process) dan tahapan pengembangan model kecerdasan artifisial untuk menyelesaikan masalah nyata.",
        "keywords": "SMA-12,rekayasa model,engineering process,pengembangan model KA",
    },
    # --- SMK Kelas 10-12 (Modul SMA-SMK PDFs) ---
    {
        "title": "Modul SMK-10: Pengoperasian & Kolaborasi Perangkat KA di Industri",
        "subject": "informatika",
        "education_level": "SMK-10",
        "grade": 10,
        "mode": "belajar",
        "pdf": "KELAS 11 SMA-SMK.pdf",
        "pages": (8, 45),
        "summary": "Pengoperasian, pengaplikasian, dan kolaborasi berbagai perangkat KA untuk produktivitas belajar dan kerja vokasi.",
        "keywords": "SMK-10,perangkat KA,kolaborasi KA,produktivitas,vokasi",
    },
    {
        "title": "Modul SMK-11: Rekayasa Prompt (Zero-Shot, Few-Shot & Evaluasi)",
        "subject": "informatika",
        "education_level": "SMK-11",
        "grade": 11,
        "mode": "belajar",
        "pdf": "KELAS 3 SMA-SMK.pdf",
        "pages": (10, 48),
        "summary": "Unsur pembentuk prompt efektif, teknik Zero-Shot & Few-Shot prompting, serta analisis dan evaluasi output KA generatif.",
        "keywords": "SMK-11,rekayasa prompt,zero-shot,few-shot,evaluasi output,KA generatif",
    },
    {
        "title": "Modul SMK-12: Pemrograman Aplikasi KA & Penerapan Library Python",
        "subject": "informatika",
        "education_level": "SMK-12",
        "grade": 12,
        "mode": "belajar",
        "pdf": "KELAS 2 SMA-SMK.pdf",
        "pages": (9, 55),
        "summary": "Dasar pemrograman kecerdasan artifisial, penerapan library KA Python, dan proyek aplikasi supervised/unsupervised learning.",
        "keywords": "SMK-12,pemrograman KA,library Python,supervised learning,proyek KA",
    },
]


def main() -> None:
    existing: list[dict[str, Any]] = []
    if SEEDS_PATH.exists():
        existing = json.loads(SEEDS_PATH.read_text(encoding="utf-8"))

    # Keep curated existing materials indexed by (education_level, title)
    merged: list[dict[str, Any]] = []
    seen: set[tuple[str, str]] = set()
    for item in existing:
        key = (item["education_level"], item["title"])
        if key not in seen:
            merged.append(item)
            seen.add(key)

    added = 0
    updated = 0
    for spec in CHAPTER_SPECS:
        content = extract_pdf_range(spec["pdf"], spec["pages"][0], spec["pages"][1])
        record = {
            "title": spec["title"],
            "subject": spec["subject"],
            "education_level": spec["education_level"],
            "grade": spec["grade"],
            "mode": spec["mode"],
            "content": content,
            "summary": spec["summary"],
            "keywords": spec["keywords"],
            "order": 0,
            "is_active": True,
        }
        key = (record["education_level"], record["title"])
        if key in seen:
            for idx, cur in enumerate(merged):
                if (cur["education_level"], cur["title"]) == key:
                    merged[idx] = record
                    updated += 1
                    break
        else:
            merged.append(record)
            seen.add(key)
            added += 1

    # Re-assign clean sequential order grouped by grade & level
    level_rank = {
        "SD-1": 1, "SD-2": 2, "SD-3": 3, "SD-4": 4, "SD-5": 5, "SD-6": 6,
        "SMP-7": 7, "SMP-8": 8, "SMP-9": 9,
        "SMA-10": 10, "SMA-11": 11, "SMA-12": 12,
        "SMK-10": 13, "SMK-11": 14, "SMK-12": 15,
    }
    merged.sort(key=lambda m: (level_rank.get(m["education_level"], 99), m.get("grade", 0)))
    for idx, item in enumerate(merged, start=1):
        item["order"] = idx

    SEEDS_PATH.write_text(json.dumps(merged, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Done! Total materials: {len(merged)} (added={added}, updated={updated})")
    by_level: dict[str, int] = {}
    for m in merged:
        by_level[m["education_level"]] = by_level.get(m["education_level"], 0) + 1
    for lvl in sorted(by_level, key=lambda x: level_rank.get(x, 99)):
        print(f"  {lvl:6s}: {by_level[lvl]} materi")


if __name__ == "__main__":
    main()
