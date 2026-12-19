import random
import re
from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.database import get_session
from app.education.models import Material
from app.practice.models import Question, QuestionType
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.materials.schemas import MaterialItem, MaterialDetail, MaterialListResponse

router = APIRouter(prefix="/api/v1/materials", tags=["materials"])


@router.get("", response_model=MaterialListResponse)
async def list_materials(
    page: int = Query(1, ge=1),
    page_size: int = Query(20, ge=1, le=100),
    subject: str | None = Query(None),
    education_level: str | None = Query(None),
    grade: int | None = Query(None),
    mode: str | None = Query(None),
    search: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    base = select(Material).where(Material.is_active == True)
    count = select(func.count(Material.id)).where(Material.is_active == True)

    if subject:
        base = base.where(Material.subject == subject)
        count = count.where(Material.subject == subject)
    if education_level:
        level_filter = (
            (Material.education_level == education_level)
            | Material.education_level.ilike(f"{education_level}-%")
        )
        base = base.where(level_filter)
        count = count.where(level_filter)
    if grade:
        base = base.where(Material.grade == grade)
        count = count.where(Material.grade == grade)
    if mode:
        base = base.where(Material.mode == mode)
        count = count.where(Material.mode == mode)
    if search:
        search_filter = Material.title.ilike(f"%{search}%") | Material.keywords.ilike(f"%{search}%")
        base = base.where(search_filter)
        count = count.where(search_filter)

    total = (await session.execute(count)).scalar()
    offset = (page - 1) * page_size
    rows = (await session.execute(
        base.order_by(Material.education_level, Material.grade, Material.order)
        .offset(offset).limit(page_size)
    )).scalars().all()

    return MaterialListResponse(
        total=total,
        page=page,
        page_size=page_size,
        items=[MaterialItem.model_validate(m) for m in rows],
    )


@router.get("/by-level")
async def materials_by_level(
    education_level: str = Query(..., description="e.g. SD-5, SMP-7, SMA-10"),
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    """Get all materials grouped by order for a specific level."""
    rows = (await session.execute(
        select(Material)
        .where(Material.education_level == education_level, Material.is_active == True)
        .order_by(Material.order)
    )).scalars().all()

    return {
        "education_level": education_level,
        "total": len(rows),
        "materials": [MaterialItem.model_validate(m) for m in rows],
    }


@router.get("/subjects")
async def get_subjects(
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    rows = (await session.execute(
        select(Material.subject).where(Material.is_active == True).distinct()
    )).scalars().all()
    return {"subjects": sorted(rows)}


@router.get("/{material_id}", response_model=MaterialDetail)
async def get_material(
    material_id: int,
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    result = await session.execute(
        select(Material).where(Material.id == material_id, Material.is_active == True)
    )
    material = result.scalar_one_or_none()
    if not material:
        raise HTTPException(status_code=404, detail="Material not found")
    return MaterialDetail.model_validate(material)


_ID_STOPWORDS = {
    "yang", "untuk", "dengan", "dalam", "adalah", "pada", "dari", "akan", "atau",
    "juga", "dapat", "tidak", "lebih", "karena", "sebagai", "seperti", "antara",
    "setiap", "secara", "yaitu", "agar", "saat", "oleh", "tetapi", "namun",
    "bisa", "harus", "sangat", "semua", "bahwa", "masih", "sudah", "belum",
    "ketika", "melalui", "berikut", "tersebut", "hingga", "selain", "hanya",
    "merupakan", "digunakan", "memiliki", "menjadi", "membuat", "contoh",
}


def _clean_for_audio(text: str, max_chars: int = 1200) -> str:
    cleaned = re.sub(r"[#*`_~>\[\]]+", " ", text or "")
    cleaned = re.sub(r"\s+", " ", cleaned).strip()
    if len(cleaned) <= max_chars:
        return cleaned
    cut = cleaned[:max_chars].rsplit(".", 1)[0]
    return (cut + ".") if len(cut) > 200 else cleaned[:max_chars]


def _extract_sentences(content: str) -> list[str]:
    raw = re.sub(r"\s+", " ", re.sub(r"[#*`_]+", " ", content or "")).strip()
    parts = re.split(r"(?<=[.!?])\s+", raw)
    return [p.strip() for p in parts if 35 <= len(p.strip()) <= 220]


def _build_study_kit(material: Material, questions: list[Question]) -> dict:
    rng = random.Random(material.id)
    sentences = _extract_sentences(material.content)

    # 1. Flashcards (dari soal terkait + poin kunci materi)
    flashcards: list[dict] = []
    for q in questions[:6]:
        ans = q.correct_answer
        if q.question_type == QuestionType.MULTIPLE_CHOICE and isinstance(q.options, dict):
            opt_text = q.options.get(q.correct_answer) or q.options.get(str(q.correct_answer).upper())
            if opt_text:
                ans = f"{q.correct_answer}. {opt_text}"
        elif q.question_type == QuestionType.TRUE_FALSE:
            ans = "Benar" if str(q.correct_answer).lower() in ("true", "benar", "1") else "Salah"
        back = ans if not q.explanation else f"{ans}\n\n{q.explanation}"
        flashcards.append({
            "front": q.question_text,
            "back": back,
            "tag": "Konsep Soal",
        })

    # Tambah flashcard dari heading/kalimat definisi di materi
    for line in (material.content or "").splitlines():
        s = line.strip(" -*•#")
        if ":" in s and 20 <= len(s) <= 200:
            left, right = s.split(":", 1)
            left, right = left.strip(), right.strip()
            if 4 <= len(left) <= 60 and len(right) >= 15:
                flashcards.append({
                    "front": f"Apa yang dimaksud dengan {left}?",
                    "back": right,
                    "tag": "Ringkasan Materi",
                })
        if len(flashcards) >= 8:
            break

    if not flashcards and sentences:
        for i, sent in enumerate(sentences[:5], start=1):
            flashcards.append({
                "front": f"Poin Penting #{i} — {material.title}",
                "back": sent,
                "tag": "Inti Materi",
            })

    # 2. Kartu Benar / Salah (True/False Swipe Cards)
    true_false_cards: list[dict] = []
    for q in questions:
        if q.question_type == QuestionType.TRUE_FALSE:
            is_true = str(q.correct_answer).strip().lower() in ("true", "benar", "1")
            true_false_cards.append({
                "statement": q.question_text,
                "is_true": is_true,
                "explanation": q.explanation or (
                    "Pernyataan ini sesuai dengan konsep materi." if is_true
                    else "Pernyataan ini kurang tepat berdasarkan materi."
                ),
            })

    # Lengkapi dari kalimat fakta materi jika kartu Benar/Salah masih < 5
    for idx, sent in enumerate(sentences):
        if len(true_false_cards) >= 6:
            break
        if idx % 2 == 0:
            true_false_cards.append({
                "statement": sent,
                "is_true": True,
                "explanation": "Benar! Pernyataan ini merupakan fakta langsung dari materi.",
            })
        else:
            # Buat pernyataan pembanding (negasi sederhana yang jelas)
            neg = None
            if " adalah " in sent:
                neg = sent.replace(" adalah ", " bukan merupakan ", 1)
            elif " dapat " in sent:
                neg = sent.replace(" dapat ", " tidak dapat ", 1)
            elif " digunakan " in sent:
                neg = sent.replace(" digunakan ", " tidak pernah digunakan ", 1)
            if neg:
                true_false_cards.append({
                    "statement": neg,
                    "is_true": False,
                    "explanation": f"Salah! Seharusnya: {sent}",
                })

    # 3. Isi Bagian Kosong (Cloze Active Recall)
    all_words = sorted({
        w for w in re.findall(r"\b[A-Za-zÀ-ÿ]{5,18}\b", material.content or "")
        if w.lower() not in _ID_STOPWORDS
    })
    cloze_cards: list[dict] = []
    used_answers: set[str] = set()
    for sent in sentences:
        if len(cloze_cards) >= 5:
            break
        candidates = [
            w for w in re.findall(r"\b[A-Za-zÀ-ÿ]{5,18}\b", sent)
            if w.lower() not in _ID_STOPWORDS and w.lower() not in used_answers
        ]
        if not candidates:
            continue
        target = max(candidates, key=len)
        distractors = [w for w in all_words if w.lower() != target.lower()]
        if len(distractors) < 3:
            continue
        chosen_dist = rng.sample(distractors, 3)
        options = [target] + chosen_dist
        rng.shuffle(options)
        pos = sent.find(target)
        if pos < 0:
            continue
        used_answers.add(target.lower())
        cloze_cards.append({
            "sentence_before": sent[:pos],
            "sentence_after": sent[pos + len(target):],
            "answer": target,
            "options": options,
            "explanation": sent,
        })

    return {
        "material_id": material.id,
        "title": material.title,
        "education_level": material.education_level,
        "audio_script": _clean_for_audio(f"{material.title}. {material.summary or ''} {material.content}"),
        "flashcards": flashcards[:8],
        "true_false_cards": true_false_cards[:6],
        "cloze_cards": cloze_cards[:5],
    }


@router.get("/{material_id}/study-kit")
async def get_material_study_kit(
    material_id: int,
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    """Generate interactive study modes (flashcards, true/false cards, cloze, audio script)."""
    result = await session.execute(
        select(Material).where(Material.id == material_id, Material.is_active == True)
    )
    material = result.scalar_one_or_none()
    if not material:
        raise HTTPException(status_code=404, detail="Material not found")

    q_rows = (await session.execute(
        select(Question).where(Question.material_id == material_id).limit(15)
    )).scalars().all()

    if len(q_rows) < 4:
        level_prefix = material.education_level.split("-")[0]
        extra = (await session.execute(
            select(Question)
            .where(
                Question.education_level.ilike(f"{level_prefix}%"),
                Question.material_id != material_id,
            )
            .limit(8)
        )).scalars().all()
        q_rows = list(q_rows) + list(extra)

    return _build_study_kit(material, list(q_rows))
