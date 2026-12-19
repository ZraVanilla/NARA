"""Device learning & practice endpoints — BELAJAR and LATIHAN modes.

The ESP32 has no user JWT, so these endpoints identify the device by
device_id plus a per-device HTTP token. They expose the data the
device needs to browse materials on the ILI9341 and to run short
practice rounds with per-question feedback.

The device is deliberately NOT given correct answers in the question
list; it must submit each answer to /questions/{id}/check to get
is_correct + explanation (which is exactly the feedback loop the
Instruksi describes: server/AI evaluates, NARA shows feedback).
"""
from fastapi import APIRouter, Depends, Header, HTTPException, Query, Response
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func
import urllib.parse

from app.core.config import settings
from app.core.database import get_session
from app.education.models import Material, UserProgress
from app.practice.models import Question, PracticeSession
from app.coding_lab.models import CodingLabSubmission, LabResult
from app.coding_lab.sandbox import run_python_sandbox
from app.practice.router import _generate_questions, _default_difficulty
from app.ai.provider import generate_speech
from app.materials.book_catalog import textbook_lesson, textbook_lessons
from app.materials.schemas import MaterialItem
from app.practice.schemas import (
    QuestionItem,
    AnswerCheck,
    AnswerCheckResult,
)
from app.core.logging import get_logger
from app.devices.auth import require_device_token
from app.auth.models import User
from app.devices.models import Device, DevicePairing
import base64

logger = get_logger(__name__)

router = APIRouter(prefix="/api/v1/devices/learn", tags=["devices-learn"])


async def _resolve_device_level(session: AsyncSession, device_id: str, requested_level: str | None = None) -> str:
    """Resolve education level based on active paired student, with fallback to requested or SD."""
    owner_level = (await session.execute(
        select(User.education_level)
        .join(DevicePairing, DevicePairing.user_id == User.id)
        .join(Device, Device.id == DevicePairing.device_id)
        .where(Device.device_id == device_id, DevicePairing.is_active.is_(True))
        .limit(1)
    )).scalar_one_or_none()

    if owner_level:
        return owner_level
    return requested_level or "SD"


# Interactive device coding challenges: mix of "arrange" (Parsons block ordering)
# and "fill" (fill-in-the-blank tokens). Submitted code is executed in the real
# Python sandbox so the console displays live stdout/errors.
_DEVICE_CODING_CHALLENGES: list[dict] = [
    # ---- SD ----
    {
        "id": 101,
        "level": "sd",
        "mode": "arrange",
        "question_text": "Susun kode agar mencetak angka 8",
        "template_lines": [],
        "blocks": [
            "print(a + b)",
            "a = 5",
            "b = 3",
            "print(a - b)",
        ],
        "slots": 3,
        "expected_output": "8",
        "solution_code": "a = 5\nb = 3\nprint(a + b)",
        "explanation": "Definisikan a dan b dulu, lalu cetak hasil a + b.",
        "points": 15,
    },
    {
        "id": 102,
        "level": "sd",
        "mode": "fill",
        "question_text": "Lengkapi fungsi untuk menyapa NARA",
        "template_lines": [
            "nama = 'NARA'",
            "___('Halo ' + nama)",
        ],
        "blocks": ["print", "input", "len", "range"],
        "slots": 1,
        "expected_output": "Halo NARA",
        "solution_code": "nama = 'NARA'\nprint('Halo ' + nama)",
        "explanation": "Fungsi print() digunakan untuk menampilkan teks ke layar.",
        "points": 15,
    },
    {
        "id": 103,
        "level": "sd",
        "mode": "arrange",
        "question_text": "Susun percabangan cek nilai lulus",
        "template_lines": [],
        "blocks": [
            "    print('Lulus')",
            "nilai = 85",
            "if nilai >= 75:",
            "    print('Ulang')",
        ],
        "slots": 3,
        "expected_output": "Lulus",
        "solution_code": "nilai = 85\nif nilai >= 75:\n    print('Lulus')",
        "explanation": "Isi variabel nilai, cek syarat if, lalu cetak Lulus dengan indentasi.",
        "points": 15,
    },
    # ---- SMP ----
    {
        "id": 201,
        "level": "smp",
        "mode": "fill",
        "question_text": "Lengkapi loop mencetak 0, 1, 2",
        "template_lines": [
            "for i in ___(3):",
            "    ___(i)",
        ],
        "blocks": ["range", "print", "len", "while"],
        "slots": 2,
        "expected_output": "0\n1\n2",
        "solution_code": "for i in range(3):\n    print(i)",
        "explanation": "range(3) menghasilkan 0, 1, 2 lalu print(i) mencetak tiap angka.",
        "points": 20,
    },
    {
        "id": 202,
        "level": "smp",
        "mode": "arrange",
        "question_text": "Susun kode menghitung total 1+2+3",
        "template_lines": [],
        "blocks": [
            "print(total)",
            "total = 0",
            "    total += i",
            "for i in [1, 2, 3]:",
        ],
        "slots": 4,
        "expected_output": "6",
        "solution_code": "total = 0\nfor i in [1, 2, 3]:\n    total += i\nprint(total)",
        "explanation": "Inisialisasi total = 0, loop tambah tiap elemen, lalu cetak total.",
        "points": 20,
    },
    {
        "id": 203,
        "level": "smp",
        "mode": "fill",
        "question_text": "Cek apakah suhu panas (> 30)",
        "template_lines": [
            "suhu = 34",
            "___ suhu > 30:",
            "    print('___')",
        ],
        "blocks": ["if", "Panas", "else", "Dingin"],
        "slots": 2,
        "expected_output": "Panas",
        "solution_code": "suhu = 34\nif suhu > 30:\n    print('Panas')",
        "explanation": "Gunakan if untuk kondisi suhu > 30 dan cetak 'Panas'.",
        "points": 20,
    },
    # ---- SMA / SMK ----
    {
        "id": 301,
        "level": "sma",
        "mode": "arrange",
        "question_text": "Susun fungsi kuadrat(4) -> 16",
        "template_lines": [],
        "blocks": [
            "print(kuadrat(4))",
            "    return x * x",
            "def kuadrat(x):",
            "    return x + x",
        ],
        "slots": 3,
        "expected_output": "16",
        "solution_code": "def kuadrat(x):\n    return x * x\nprint(kuadrat(4))",
        "explanation": "Definisikan fungsi def kuadrat(x), kembalikan x * x, lalu panggil print(kuadrat(4)).",
        "points": 25,
    },
    {
        "id": 302,
        "level": "sma",
        "mode": "fill",
        "question_text": "Hitung jumlah elemen list sensor",
        "template_lines": [
            "data = [12, 18, 25, 30]",
            "n = ___(data)",
            "___(n)",
        ],
        "blocks": ["len", "print", "sum", "max"],
        "slots": 2,
        "expected_output": "4",
        "solution_code": "data = [12, 18, 25, 30]\nn = len(data)\nprint(n)",
        "explanation": "len(data) mengembalikan jumlah item (4), lalu print(n) menampilkannya.",
        "points": 25,
    },
    {
        "id": 303,
        "level": "sma",
        "mode": "arrange",
        "question_text": "Filter angka genap dari list",
        "template_lines": [],
        "blocks": [
            "print(genap)",
            "nums = [1, 2, 3, 4]",
            "genap = [x for x in nums if x % 2 == 0]",
            "genap = [x for x in nums if x % 2 == 1]",
        ],
        "slots": 3,
        "expected_output": "[2, 4]",
        "solution_code": "nums = [1, 2, 3, 4]\ngenap = [x for x in nums if x % 2 == 0]\nprint(genap)",
        "explanation": "Buat list nums, filter x % 2 == 0 untuk bilangan genap, lalu cetak.",
        "points": 25,
    },
]


def _get_device_challenges(level: str, limit: int) -> list[dict]:
    selected = [c for c in _DEVICE_CODING_CHALLENGES if c["level"] == level]
    if len(selected) < limit:
        others = [c for c in _DEVICE_CODING_CHALLENGES if c["level"] != level]
        selected.extend(others)
    return selected[:limit]


@router.get("/profile")
async def device_get_profile(
    device_id: str = Query(...),
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    """Return paired student's real level, XP, streak, and badge flags for the console Profile screen."""
    require_device_token(device_id, x_nara_device_token)
    owner = (await session.execute(
        select(User)
        .join(DevicePairing, DevicePairing.user_id == User.id)
        .join(Device, Device.id == DevicePairing.device_id)
        .where(Device.device_id == device_id, DevicePairing.is_active.is_(True))
        .limit(1)
    )).scalar_one_or_none()

    if not owner:
        return {
            "device_id": device_id,
            "paired": False,
            "education_level": "SD",
            "xp": 0,
            "streak_days": 0,
            "coding_passed": 0,
            "practice_completed": 0,
        }

    coding_passed = (await session.execute(
        select(func.count(CodingLabSubmission.id)).where(
            CodingLabSubmission.user_id == owner.id,
            CodingLabSubmission.result == LabResult.PASSED,
        )
    )).scalar() or 0

    practice_completed = (await session.execute(
        select(func.count(PracticeSession.id)).where(
            PracticeSession.user_id == owner.id,
            PracticeSession.completed_at.isnot(None),
        )
    )).scalar() or 0

    xp = int(coding_passed) * 20 + int(practice_completed) * 15
    streak_days = min(30, max(1 if xp > 0 else 0, (int(coding_passed) + int(practice_completed))))

    return {
        "device_id": device_id,
        "paired": True,
        "education_level": owner.education_level or "SD",
        "xp": xp,
        "streak_days": streak_days,
        "coding_passed": int(coding_passed),
        "practice_completed": int(practice_completed),
    }


@router.get("/book-materials")
async def device_list_book_materials(
    device_id: str,
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    require_device_token(device_id, x_nara_device_token)
    owner = (await session.execute(
        select(User.education_level, User.grade)
        .join(DevicePairing, DevicePairing.user_id == User.id)
        .join(Device, Device.id == DevicePairing.device_id)
        .where(Device.device_id == device_id, DevicePairing.is_active.is_(True))
        .limit(1)
    )).one_or_none()
    level = ((owner.education_level if owner else None) or "SD").strip().upper()
    if owner and owner.grade and level in {"SD", "SMP", "SMA", "SMK"}:
        level = f"{level}-{owner.grade}"
    return {
        "device_id": device_id,
        "education_level": level,
        "materials": [lesson.payload(include_content=False) for lesson in textbook_lessons(level)],
    }


@router.get("/book-materials/{material_id}")
async def device_get_book_material(
    material_id: int,
    device_id: str,
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
):
    require_device_token(device_id, x_nara_device_token)
    lesson = textbook_lesson(material_id)
    if lesson is None:
        raise HTTPException(status_code=404, detail="Materi buku tidak ditemukan")
    return lesson.payload()


@router.get("/materials")
async def device_list_materials(
    device_id: str = Query(...),
    education_level: str | None = Query(None, description="If omitted, auto-resolved from paired student account"),
    subject: str | None = Query(None),
    limit: int = Query(20, ge=1, le=50),
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    """List active materials for a level (prefix match: 'SD' matches SD-5/SD-6).
    If education_level is not provided, resolves from the currently paired student account."""
    require_device_token(device_id, x_nara_device_token)
    if not education_level:
        education_level = await _resolve_device_level(session, device_id)

    base = select(Material).where(Material.is_active == True)
    if education_level:
        base = base.where(
            (Material.education_level == education_level)
            | (Material.education_level.like(f"{education_level}-%"))
        )
    if subject:
        base = base.where(Material.subject == subject)
    rows = (await session.execute(
        base.order_by(Material.education_level, Material.grade, Material.order).limit(limit)
    )).scalars().all()
    return {
        "device_id": device_id,
        "education_level": education_level,
        "total": len(rows),
        "materials": [MaterialItem.model_validate(m) for m in rows],
    }


@router.get("/materials/{material_id}")
async def device_get_material(
    device_id: str,
    material_id: int,
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    """Full material (with content) for the device to page through on the LCD."""
    require_device_token(device_id, x_nara_device_token)
    result = await session.execute(
        select(Material).where(Material.id == material_id, Material.is_active == True)
    )
    material = result.scalar_one_or_none()
    if not material:
        raise HTTPException(status_code=404, detail="Material not found")

    # Sinkronkan progres baca materi konsol ke akun siswa yang ter-pair
    owner_id = (await session.execute(
        select(DevicePairing.user_id)
        .join(Device, Device.id == DevicePairing.device_id)
        .where(Device.device_id == device_id, DevicePairing.is_active.is_(True))
        .limit(1)
    )).scalar_one_or_none()
    if owner_id is not None:
        existing_prog = (await session.execute(
            select(UserProgress).where(
                UserProgress.user_id == owner_id,
                UserProgress.material_id == material.id,
            )
        )).scalar_one_or_none()
        if existing_prog is None:
            session.add(UserProgress(user_id=owner_id, material_id=material.id, completed=False))
            await session.commit()

    return {
        "id": material.id,
        "title": material.title,
        "subject": material.subject,
        "content": material.content,
    }


@router.get("/practice/questions")
async def device_get_questions(
    device_id: str,
    education_level: str | None = Query(None, description="e.g. SD, SD-5, SMP-8. If omitted, resolved from paired student account"),
    subject: str | None = Query(None),
    question_count: int = Query(5, ge=1, le=20),
    difficulty: str | None = Query(None),
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    """Fetch a practice set. No correct answers included - the device asks the
    user then submits to /questions/{id}/check for evaluation.
    If education_level is not provided, resolves from the currently paired student account."""
    require_device_token(device_id, x_nara_device_token)
    if not education_level:
        education_level = await _resolve_device_level(session, device_id)

    questions = await _generate_questions(
        session, None, education_level, subject, question_count, difficulty,
    )
    return {
        "device_id": device_id,
        "education_level": education_level,
        "subject": subject,
        "total": len(questions),
        "questions": [
            QuestionItem(
                id=q.id,
                material_id=q.material_id,
                question_type=q.question_type.value,
                difficulty=q.difficulty.value,
                question_text=q.question_text,
                options=q.options,
                points=q.points,
                order=q.order,
            ) for q in questions
        ],
    }


@router.post("/speak")
async def device_speak(data: dict, x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token")):
    """TTS for the device: send text, get back base64 16 kHz PCM WAV audio.

    Used by the 'teman belajar' flow: when a user answers questions on the
    website, the server pushes a 'speak' command to the paired device with
    the feedback text, and the device calls this endpoint to fetch audio.
    """
    text = (data or {}).get("text", "").strip()
    device_id = (data or {}).get("device_id", "")
    require_device_token(device_id, x_nara_device_token)
    if not text:
        raise HTTPException(status_code=400, detail="Missing text payload")

    try:
        wav = await generate_speech(text, voice="alloy", as_pcm=True)
    except Exception as e:
        logger.error("TTS error", device_id=device_id, error=str(e))
        raise HTTPException(status_code=502, detail="TTS failed")

    return {
        "device_id": device_id,
        "text": text,
        "audio": base64.b64encode(wav).decode(),
        "sample_rate": 16000,
    }


@router.get("/speak/audio")
async def device_speak_audio(
    text: str = Query(...),
    device_id: str = Query(...),
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
):
    """Stream raw 16 kHz mono 16-bit PCM WAV audio for the device's MAX98357 speaker."""
    require_device_token(device_id, x_nara_device_token)
    try:
        wav = await generate_speech(text, voice="alloy", as_pcm=True)
        return Response(content=wav, media_type="audio/wav")
    except Exception as e:
        logger.error("TTS audio stream error", device_id=device_id, error=str(e))
        raise HTTPException(status_code=502, detail="TTS stream failed")


@router.post("/practice/questions/{question_id}/check", response_model=AnswerCheckResult)
async def device_check_answer(
    question_id: int,
    data: AnswerCheck,
    device_id: str = Query(...),
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    require_device_token(device_id, x_nara_device_token)
    question = (await session.execute(
        select(Question).where(Question.id == question_id)
    )).scalar_one_or_none()

    if not question:
        raise HTTPException(status_code=404, detail="Question not found")

    is_correct = data.answer.strip().lower() == question.correct_answer.strip().lower()

    tts_url = None
    if not is_correct:
        tts_text = f"Jawaban yang benar adalah {question.correct_answer}. {question.explanation or ''}".strip()
        encoded = urllib.parse.quote(tts_text)
        base = settings.PUBLIC_API_URL or f"http://192.168.1.6:8000"
        tts_url = f"{base}/api/v1/devices/learn/speak/audio?device_id={device_id}&text={encoded}"

    return AnswerCheckResult(
        is_correct=is_correct,
        correct_answer=question.correct_answer,
        explanation=question.explanation,
        points_earned=question.points if is_correct else 0,
        tts_url=tts_url,
    )


@router.get("/coding-questions")
async def device_get_coding_questions(
    device_id: str,
    education_level: str | None = Query(None),
    limit: int = Query(5, ge=1, le=10),
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    """Expose interactive Coding Lab challenges (arrange blocks & fill tokens)
    for the handheld console's mini code editor."""
    require_device_token(device_id, x_nara_device_token)
    if not education_level:
        education_level = await _resolve_device_level(session, device_id)
    level = education_level.split("-", 1)[0].lower()
    if level == "smk":
        level = "sma"

    challenges = _get_device_challenges(level, limit)
    return {
        "device_id": device_id,
        "education_level": education_level,
        "total": len(challenges),
        "questions": [
            {
                "id": ch["id"],
                "mode": ch["mode"],
                "question_text": ch["question_text"],
                "template_lines": ch["template_lines"],
                "blocks": ch["blocks"],
                "slots": ch["slots"],
            }
            for ch in challenges
        ],
    }


@router.post("/coding-questions/{question_id}/check")
async def device_check_coding_answer(
    question_id: int,
    data: AnswerCheck,
    device_id: str = Query(...),
    x_nara_device_token: str | None = Header(None, alias="X-NARA-Device-Token"),
    session: AsyncSession = Depends(get_session),
):
    """Run the student's assembled Python code in the sandbox and return live output."""
    require_device_token(device_id, x_nara_device_token)
    challenge = next((c for c in _DEVICE_CODING_CHALLENGES if c["id"] == question_id), None)
    if not challenge:
        raise HTTPException(status_code=404, detail="Coding challenge not found")

    code = (data.answer or "").strip()
    if not code:
        raise HTTPException(status_code=400, detail="Kode kosong")

    sandbox_res = await run_python_sandbox(
        code=code,
        test_cases=[],
        expected_output=challenge["expected_output"],
        timeout_seconds=4,
    )
    is_correct = sandbox_res["result"] == "passed"
    raw_output = (sandbox_res.get("output") or "").strip()
    raw_err = (sandbox_res.get("error_message") or "").strip()

    if raw_err:
        # Keep the last concise error line for the 480x320 screen
        err_lines = [ln.strip() for ln in raw_err.splitlines() if ln.strip()]
        display_output = err_lines[-1] if err_lines else "Syntax/Runtime Error"
    elif raw_output:
        display_output = raw_output
    else:
        display_output = "(tidak ada output)"

    explanation = challenge["explanation"]
    if not is_correct:
        explanation = f"Target output: {challenge['expected_output']}. {challenge['explanation']}"

    tts_url = None
    if not is_correct:
        tts_text = f"Belum tepat. Output yang diharapkan adalah {challenge['expected_output']}. {challenge['explanation']}"
        encoded = urllib.parse.quote(tts_text)
        base = settings.PUBLIC_API_URL or "http://192.168.1.6:8000"
        tts_url = f"{base}/api/v1/devices/learn/speak/audio?device_id={device_id}&text={encoded}"

    return {
        "is_correct": is_correct,
        "output": display_output,
        "expected_output": challenge["expected_output"],
        "correct_answer": challenge["solution_code"],
        "explanation": explanation,
        "points_earned": challenge["points"] if is_correct else 0,
        "tts_url": tts_url,
    }
