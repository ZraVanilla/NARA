"""Coding Lab API — exercises + sandbox evaluation."""
import json
from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.config import settings
from app.core.database import get_session
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.coding_lab.models import CodingLabExercise, CodingLabSubmission, LabResult
from app.coding_lab.schemas import (
    ExerciseCreate, ExerciseOut, ExerciseListItem, ExerciseListResponse,
    CodeSubmit, SubmissionOut, SubmissionListItem, SubmissionListResponse,
)
from app.coding_lab.sandbox import run_python_sandbox
from app.practice.router import _speak_to_paired_device
from app.core.logging import get_logger

logger = get_logger(__name__)
router = APIRouter(prefix="/api/v1/coding-lab", tags=["coding_lab"])


def _build_coding_speech(exercise: CodingLabExercise, sandbox_result: dict) -> str:
    """Bangun narasi suara ramah siswa untuk dibacakan oleh konsol IoT NARA."""
    res = sandbox_result.get("result", "error")
    title = exercise.title or "latihan coding"
    if res == "passed":
        return f"Mantap! Kode kamu untuk {title} berhasil lulus semua pengujian. Lanjutkan ke tantangan berikutnya ya!"

    if res == "timeout":
        return f"Program kamu di {title} berhenti karena terlalu lama berjalan. Kemungkinan ada perulangan tanpa henti, coba cek kondisi loop kamu ya."

    if res == "error":
        err = (sandbox_result.get("error_message") or "").strip()
        last_line = next((ln.strip() for ln in reversed(err.splitlines()) if ln.strip()), "")
        if "SyntaxError" in last_line:
            hint = "Ada kesalahan penulisan sintaks Python, misalnya tanda titik dua, kurung, atau tanda kutip yang kurang."
        elif "IndentationError" in last_line:
            hint = "Ada kesalahan indentasi atau spasi di awal baris kode kamu."
        elif "NameError" in last_line:
            hint = "Ada nama variabel atau fungsi yang belum didefinisikan atau salah ketik."
        elif "TypeError" in last_line:
            hint = "Ada tipe data yang tidak cocok saat dioperasikan, misalnya menggabungkan teks dengan angka."
        elif "ZeroDivisionError" in last_line:
            hint = "Kode kamu mencoba membagi angka dengan nol."
        else:
            hint = f"Terjadi error saat menjalankan kode: {last_line[:120]}" if last_line else "Terjadi error saat menjalankan kode."
        return f"Ups, kode kamu di {title} masih ada error. {hint} Coba perbaiki lalu jalankan lagi ya."

    # failed (output / test case mismatch)
    got = (sandbox_result.get("output") or "").strip()
    expected = (exercise.expected_output or "").strip()
    if got and expected:
        return f"Hasil kode {title} belum tepat. Output kamu adalah {got[:60]}, sedangkan yang diharapkan adalah {expected[:60]}. Coba periksa lagi logikanya ya."
    return f"Hasil kode {title} masih belum sesuai target pengujian. Coba periksa kembali alur kode kamu ya."


# ── Exercises ──

@router.get("/exercises", response_model=ExerciseListResponse)
async def list_exercises(
    subject: str | None = Query(None),
    education_level: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    base = select(CodingLabExercise).where(CodingLabExercise.is_active == True)
    count = select(func.count(CodingLabExercise.id)).where(CodingLabExercise.is_active == True)

    if subject:
        base = base.where(CodingLabExercise.subject == subject)
        count = count.where(CodingLabExercise.subject == subject)
    if education_level:
        base = base.where(CodingLabExercise.education_level == education_level)
        count = count.where(CodingLabExercise.education_level == education_level)

    total = (await session.execute(count)).scalar()
    rows = (await session.execute(
        base.order_by(CodingLabExercise.order)
    )).scalars().all()

    return ExerciseListResponse(
        total=total,
        items=[ExerciseListItem.model_validate(e) for e in rows],
    )


@router.get("/exercises/{exercise_id}", response_model=ExerciseOut)
async def get_exercise(
    exercise_id: int,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    ex = (await session.execute(
        select(CodingLabExercise).where(CodingLabExercise.id == exercise_id)
    )).scalar_one_or_none()

    if not ex:
        raise HTTPException(status_code=404, detail="Exercise not found")

    return ExerciseOut.model_validate(ex)


# ── Submission & Evaluation ──

@router.post("/exercises/{exercise_id}/submit", response_model=SubmissionOut)
async def submit_code(
    exercise_id: int,
    body: CodeSubmit,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    if not settings.CODING_LAB_EXECUTION_ENABLED:
        raise HTTPException(
            status_code=503,
            detail="Coding Lab code execution is disabled by server configuration",
        )

    ex = (await session.execute(
        select(CodingLabExercise).where(CodingLabExercise.id == exercise_id)
    )).scalar_one_or_none()

    if not ex:
        raise HTTPException(status_code=404, detail="Exercise not found")

    code = body.code.strip()
    if not code:
        raise HTTPException(status_code=400, detail="Code cannot be empty")

    # Parse test cases
    try:
        test_cases = json.loads(ex.test_cases) if ex.test_cases else []
    except json.JSONDecodeError:
        test_cases = []

    # Run sandbox
    sandbox_result = await run_python_sandbox(code, test_cases, ex.expected_output)

    # Persist submission
    sub = CodingLabSubmission(
        user_id=current_user.id,
        exercise_id=exercise_id,
        code=code,
        language=ex.language,
        result=LabResult(sandbox_result["result"]),
        output=sandbox_result["output"],
        error_message=sandbox_result.get("error_message", ""),
        passed_count=sandbox_result["passed_count"],
        total_count=sandbox_result["total_count"],
        execution_time_ms=sandbox_result["execution_time_ms"],
        points_earned=ex.points if sandbox_result["result"] == "passed" else 0,
    )
    session.add(sub)
    await session.commit()
    await session.refresh(sub)

    # Teman Belajar IoT: kirim respon suara otomatis ke konsol ESP32 yang ter-pair
    try:
        speech_text = _build_coding_speech(ex, sandbox_result)
        await _speak_to_paired_device(session, current_user.id, speech_text)
    except Exception as exc:
        logger.warning("Failed to trigger IoT voice feedback for coding_lab", error=str(exc))

    return SubmissionOut.model_validate(sub)


# ── Submission History ──

@router.get("/submissions", response_model=SubmissionListResponse)
async def list_submissions(
    exercise_id: int | None = Query(None),
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    base = select(CodingLabSubmission).where(
        CodingLabSubmission.user_id == current_user.id
    )
    count = select(func.count(CodingLabSubmission.id)).where(
        CodingLabSubmission.user_id == current_user.id
    )

    if exercise_id:
        base = base.where(CodingLabSubmission.exercise_id == exercise_id)
        count = count.where(CodingLabSubmission.exercise_id == exercise_id)

    total = (await session.execute(count)).scalar()
    rows = (await session.execute(
        base.order_by(CodingLabSubmission.submitted_at.desc())
    )).scalars().all()

    return SubmissionListResponse(
        total=total,
        items=[SubmissionListItem.model_validate(s) for s in rows],
    )


@router.get("/submissions/{submission_id}", response_model=SubmissionOut)
async def get_submission(
    submission_id: int,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    sub = (await session.execute(
        select(CodingLabSubmission).where(
            CodingLabSubmission.id == submission_id,
            CodingLabSubmission.user_id == current_user.id,
        )
    )).scalar_one_or_none()

    if not sub:
        raise HTTPException(status_code=404, detail="Submission not found")

    return SubmissionOut.model_validate(sub)
