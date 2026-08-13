"""Coding Lab API — exercises + sandbox evaluation."""
import json
from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.database import get_session
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.coding_lab.models import CodingLabExercise, CodingLabSubmission, LabResult
from app.coding_lab.schemas import (
    ExerciseCreate, ExerciseOut, ExerciseListItem, ExerciseListResponse,
    CodeSubmit, SubmissionOut, SubmissionListItem, SubmissionListResponse,
)
from app.coding_lab.sandbox import run_python_sandbox

router = APIRouter(prefix="/api/v1/coding-lab", tags=["coding_lab"])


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
