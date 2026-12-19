import random
from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func, and_

from app.core.database import get_session
from app.education.models import Material
from app.practice.models import Question, PracticeSession, PracticeAnswer
from app.devices.models import Device, DevicePairing
from app.mqtt.client import mqtt_service
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.websocket.manager import ws_manager
from app.practice.schemas import (
    QuestionItem, QuestionWithAnswer, AnswerSubmission, AnswerCheck, AnswerCheckResult,
    SessionStart, SessionResult, SessionListItem, SessionListResponse,
)
from datetime import datetime, timezone

router = APIRouter(prefix="/api/v1/practice", tags=["practice"])


async def _speak_to_paired_device(
    session: AsyncSession,
    user_id: int,
    text: str,
    max_chars: int = 600,
):
    """Kirim teks pembahasan ke device ter-pair milik user via MQTT 'speak'.

    Device menerima command dan memanggil /devices/learn/speak untuk
    mendapatkan audio, lalu membacakannya lewat speaker (teman belajar).
    """
    if not text.strip():
        return
    text = text.strip()[:max_chars]

    rows = (await session.execute(
        select(Device.device_id)
        .join(DevicePairing, DevicePairing.device_id == Device.id)
        .where(
            DevicePairing.user_id == user_id,
            DevicePairing.is_active == True,
            Device.status == "online",
        )
    )).scalars().all()

    if not rows:
        return

    for device_id in rows:
        await mqtt_service.publish(device_id, "speak", {"text": text})


async def speak_missed_questions_to_device(
    session: AsyncSession,
    user_id: int,
    answer_details: list[dict],
):
    """Buat narasi pembahasan untuk jawaban yang salah lalu bacakan."""
    missed = [a for a in answer_details if not a["is_correct"]]
    if not missed:
        await _speak_to_paired_device(session, user_id, "Semua jawabanmu benar! Kerja bagus, lanjutkan semangat belajarnya.")
        return

    if len(missed) == 1:
        head = f"Kamu salah di 1 soal. "
    else:
        head = f"Kamu salah di {len(missed)} soal. Mari kita bahas. "

    parts = [head]
    for i, m in enumerate(missed[:3], 1):
        q = m.get("question_text", "")
        correct = m.get("correct_answer", "")
        explanation = (m.get("explanation") or "").strip()
        parts.append(
            f"Soal ke {i}. {q}. "
            f"Jawaban yang benar adalah {correct}. "
            + (f"{explanation} " if explanation else "")
        )
    await _speak_to_paired_device(session, user_id, "".join(parts))


async def _generate_questions(
    session: AsyncSession,
    material_id: int | None,
    education_level: str | None,
    subject: str | None,
    question_count: int,
    difficulty: str | None,
) -> list[Question]:
    base = select(Question).where(Question.is_active == True)

    if material_id:
        base = base.where(Question.material_id == material_id)
    elif education_level:
        sub = select(Material.id).where(Material.is_active == True)
        sub = sub.where(
            (Material.education_level == education_level)
            | (Material.education_level.like(f"{education_level}-%"))
        )
        if subject:
            sub = sub.where(Material.subject == subject)
        material_ids = (await session.execute(sub)).scalars().all()
        if not material_ids:
            raise HTTPException(status_code=400, detail="No materials found for the given criteria")
        base = base.where(Question.material_id.in_(material_ids))
    else:
        raise HTTPException(status_code=400, detail="Specify material_id or education_level")

    if not difficulty and education_level:
        difficulty = _default_difficulty(education_level)

    if difficulty:
        base = base.where(Question.difficulty == difficulty)

    questions = (await session.execute(base.order_by(Question.order))).scalars().all()

    if len(questions) < question_count:
        # Fall back: loosen difficulty filter if not enough questions
        if difficulty:
            loose = select(Question).where(Question.is_active == True)
            if material_id:
                loose = loose.where(Question.material_id == material_id)
            elif education_level:
                sub = select(Material.id).where(Material.is_active == True)
                sub = sub.where(
                    (Material.education_level == education_level)
                    | (Material.education_level.like(f"{education_level}-%"))
                )
                if subject:
                    sub = sub.where(Material.subject == subject)
                material_ids = (await session.execute(sub)).scalars().all()
                loose = loose.where(Question.material_id.in_(material_ids))
            questions = (await session.execute(loose.order_by(Question.order))).scalars().all()

    if len(questions) < question_count:
        question_count = len(questions)

    if question_count == 0:
        raise HTTPException(status_code=400, detail="No questions available for the given criteria")

    return random.sample(questions, question_count)


def _default_difficulty(education_level: str) -> str | None:
    """Pick difficulty appropriate for the jenjang (SD easy, SMP medium, SMA/SMK hard)."""
    level = (education_level or "").split("-")[0].upper()
    if level == "SD":
        return "easy"
    if level == "SMP":
        return "medium"
    if level in ("SMA", "SMK"):
        return "hard"
    return None


@router.post("/sessions", response_model=dict, status_code=201)
async def start_practice_session(
    data: SessionStart,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    questions = await _generate_questions(
        session, data.material_id, data.education_level,
        data.subject, data.question_count, data.difficulty,
    )

    first_q = questions[0]
    material = (await session.execute(
        select(Material).where(Material.id == first_q.material_id)
    )).scalar_one_or_none()

    practice = PracticeSession(
        user_id=current_user.id,
        material_id=data.material_id,
        education_level=data.education_level,
        subject=data.subject,
        total_questions=len(questions),
        max_score=sum(q.points for q in questions),
        question_ids=[q.id for q in questions],
    )
    session.add(practice)
    await session.flush()
    await session.refresh(practice)

    return {
        "session_id": practice.id,
        "total_questions": len(questions),
        "max_score": practice.max_score,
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
        ]
    }


@router.post("/sessions/{session_id}/submit", response_model=SessionResult)
async def submit_practice_answers(
    session_id: int,
    answers: list[AnswerSubmission],
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    practice = (await session.execute(
        select(PracticeSession).where(
            PracticeSession.id == session_id,
            PracticeSession.user_id == current_user.id,
        )
    )).scalar_one_or_none()

    if not practice:
        raise HTTPException(status_code=404, detail="Practice session not found")
    if practice.completed:
        raise HTTPException(status_code=400, detail="Session already completed")
    if len(answers) != practice.total_questions:
        raise HTTPException(status_code=400, detail="Jumlah jawaban tidak sesuai jumlah soal")
    submitted_ids = [answer.question_id for answer in answers]
    if len(set(submitted_ids)) != len(submitted_ids):
        raise HTTPException(status_code=400, detail="Soal tidak boleh dijawab lebih dari sekali")
    allowed_ids = set(practice.question_ids or [])
    if allowed_ids and set(submitted_ids) != allowed_ids:
        raise HTTPException(status_code=400, detail="Jawaban tidak sesuai dengan soal pada session")

    correct_count = 0
    total_score = 0
    answer_details = []

    for ans in answers:
        question = (await session.execute(
            select(Question).where(Question.id == ans.question_id, Question.is_active == True)
        )).scalar_one_or_none()

        if not question:
            continue

        is_correct = ans.answer.strip().lower() == question.correct_answer.strip().lower()
        points = question.points if is_correct else 0

        practice_answer = PracticeAnswer(
            session_id=session_id,
            question_id=ans.question_id,
            user_answer=ans.answer,
            is_correct=is_correct,
            points_earned=points,
        )
        session.add(practice_answer)

        if is_correct:
            correct_count += 1
        total_score += points

        answer_details.append({
            "question_id": ans.question_id,
            "question_text": question.question_text,
            "user_answer": ans.answer,
            "correct_answer": question.correct_answer,
            "is_correct": is_correct,
            "points_earned": points,
            "max_points": question.points,
            "explanation": question.explanation,
        })

    practice.correct_count = correct_count
    practice.total_score = total_score
    practice.percentage = round((total_score / practice.max_score * 100), 1) if practice.max_score > 0 else 0
    practice.completed = True
    practice.completed_at = datetime.now(timezone.utc)

    session.add(practice)
    await session.flush()
    await session.refresh(practice)

    # Notify via WebSocket
    await ws_manager.send_to_user(
        current_user.id,
        ws_manager.EVENT_PRACTICE_COMPLETE,
        {
            "session_id": practice.id,
            "material_id": practice.material_id,
            "correct_count": correct_count,
            "total_score": total_score,
            "percentage": practice.percentage,
            "subject": practice.subject,
            "education_level": practice.education_level,
        },
    )

    # Teman belajar: bacakan pembahasan jawaban salah lewat device ter-pair.
    await speak_missed_questions_to_device(session, current_user.id, answer_details)

    return SessionResult(
        session_id=practice.id,
        material_id=practice.material_id,
        total_questions=practice.total_questions,
        correct_count=correct_count,
        total_score=total_score,
        max_score=practice.max_score,
        percentage=practice.percentage,
        completed=True,
        answers=answer_details,
        created_at=practice.created_at,
        completed_at=practice.completed_at,
    )


@router.post("/questions/{question_id}/check", response_model=AnswerCheckResult)
async def check_practice_answer(
    question_id: int,
    data: AnswerCheck,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    question = (await session.execute(
        select(Question).where(Question.id == question_id)
    )).scalar_one_or_none()

    if not question:
        raise HTTPException(status_code=404, detail="Question not found")

    is_correct = data.answer.strip().lower() == question.correct_answer.strip().lower()

    from app.devices.companion import build_reaction_text, speak_to_user_devices
    await speak_to_user_devices(
        session,
        current_user.id,
        build_reaction_text(
            "study_correct" if is_correct else "study_wrong",
            user_name=current_user.name,
            detail=(
                None
                if is_correct
                else f"Jawaban yang benar adalah {question.correct_answer}. {question.explanation or ''}"
            ),
        ),
    )

    return AnswerCheckResult(
        is_correct=is_correct,
        correct_answer=question.correct_answer,
        explanation=question.explanation,
        points_earned=question.points if is_correct else 0,
    )


@router.get("/sessions", response_model=SessionListResponse)
async def list_practice_sessions(
    subject: str | None = Query(None),
    completed: bool | None = Query(None),
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    base = select(PracticeSession).where(PracticeSession.user_id == current_user.id)
    count = select(func.count(PracticeSession.id)).where(PracticeSession.user_id == current_user.id)

    if subject:
        base = base.where(PracticeSession.subject == subject)
        count = count.where(PracticeSession.subject == subject)
    if completed is not None:
        base = base.where(PracticeSession.completed == completed)
        count = count.where(PracticeSession.completed == completed)

    total = (await session.execute(count)).scalar()
    rows = (await session.execute(
        base.order_by(PracticeSession.created_at.desc())
    )).scalars().all()

    return SessionListResponse(
        total=total,
        items=[SessionListItem.model_validate(s) for s in rows],
    )


@router.get("/sessions/{session_id}", response_model=SessionResult)
async def get_practice_session_detail(
    session_id: int,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    practice = (await session.execute(
        select(PracticeSession).where(
            PracticeSession.id == session_id,
            PracticeSession.user_id == current_user.id,
        )
    )).scalar_one_or_none()

    if not practice:
        raise HTTPException(status_code=404, detail="Practice session not found")

    # Get answers
    answers = (await session.execute(
        select(PracticeAnswer, Question)
        .join(Question, PracticeAnswer.question_id == Question.id)
        .where(PracticeAnswer.session_id == session_id)
        .order_by(PracticeAnswer.id)
    )).all()

    answer_details = []
    for pa, q in answers:
        answer_details.append({
            "question_id": q.id,
            "question_text": q.question_text,
            "user_answer": pa.user_answer,
            "correct_answer": q.correct_answer,
            "is_correct": pa.is_correct,
            "points_earned": pa.points_earned,
            "max_points": q.points,
            "explanation": q.explanation,
        })

    return SessionResult(
        session_id=practice.id,
        material_id=practice.material_id,
        total_questions=practice.total_questions,
        correct_count=practice.correct_count,
        total_score=practice.total_score,
        max_score=practice.max_score,
        percentage=practice.percentage,
        completed=practice.completed,
        answers=answer_details,
        created_at=practice.created_at,
        completed_at=practice.completed_at,
    )


@router.get("/stats")
async def get_practice_stats(
    education_level: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    base = select(PracticeSession).where(
        PracticeSession.user_id == current_user.id,
        PracticeSession.completed == True,
    )
    if education_level:
        base = base.where(PracticeSession.education_level == education_level)

    rows = (await session.execute(base)).scalars().all()

    if not rows:
        return {
            "total_sessions": 0,
            "total_questions_attempted": 0,
            "total_correct": 0,
            "average_percentage": 0.0,
            "best_percentage": 0.0,
            "worst_percentage": 0.0,
        }

    percentages = [r.percentage for r in rows]
    return {
        "total_sessions": len(rows),
        "total_questions_attempted": sum(r.total_questions for r in rows),
        "total_correct": sum(r.correct_count for r in rows),
        "average_percentage": round(sum(percentages) / len(percentages), 1),
        "best_percentage": round(max(percentages), 1),
        "worst_percentage": round(min(percentages), 1),
    }
