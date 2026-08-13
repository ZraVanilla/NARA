"""Device learning & practice endpoints — BELAJAR and LATIHAN modes.

The ESP32 has no user JWT, so these endpoints identify the device by
device_id (same pattern as devices/voice.py). They expose the data the
device needs to browse materials on the ILI9341 and to run short
practice rounds with per-question feedback.

The device is deliberately NOT given correct answers in the question
list; it must submit each answer to /questions/{id}/check to get
is_correct + explanation (which is exactly the feedback loop the
Instruksi describes: server/AI evaluates, NARA shows feedback).
"""
from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.database import get_session
from app.education.models import Material
from app.practice.models import Question
from app.practice.router import _generate_questions, _default_difficulty
from app.ai.provider import generate_speech
from app.materials.schemas import MaterialItem
from app.practice.schemas import (
    QuestionItem,
    AnswerCheck,
    AnswerCheckResult,
)
from app.core.logging import get_logger
import base64

logger = get_logger(__name__)

router = APIRouter(prefix="/api/v1/devices/learn", tags=["devices-learn"])


@router.get("/materials")
async def device_list_materials(
    device_id: str = Query(...),
    education_level: str = Query("SD"),
    subject: str | None = Query(None),
    limit: int = Query(20, ge=1, le=50),
    session: AsyncSession = Depends(get_session),
):
    """List active materials for a level (prefix match: 'SD' matches SD-5/SD-6)."""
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
    session: AsyncSession = Depends(get_session),
):
    """Full material (with content) for the device to page through on the LCD."""
    result = await session.execute(
        select(Material).where(Material.id == material_id, Material.is_active == True)
    )
    material = result.scalar_one_or_none()
    if not material:
        raise HTTPException(status_code=404, detail="Material not found")
    return {
        "id": material.id,
        "title": material.title,
        "subject": material.subject,
        "content": material.content,
    }


@router.get("/practice/questions")
async def device_get_questions(
    device_id: str,
    education_level: str = Query(..., description="e.g. SD, SD-5, SMP-8"),
    subject: str | None = Query(None),
    question_count: int = Query(5, ge=1, le=20),
    difficulty: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
):
    """Fetch a practice set. No correct answers included - the device asks the
    user then submits to /questions/{id}/check for evaluation."""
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
async def device_speak(data: dict):
    """TTS for the device: send text, get back base64 16 kHz PCM WAV audio.

    Used by the 'teman belajar' flow: when a user answers questions on the
    website, the server pushes a 'speak' command to the paired device with
    the feedback text, and the device calls this endpoint to fetch audio.
    """
    text = (data or {}).get("text", "").strip()
    device_id = (data or {}).get("device_id", "")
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


@router.post("/practice/questions/{question_id}/check", response_model=AnswerCheckResult)
async def device_check_answer(
    question_id: int,
    data: AnswerCheck,
    device_id: str = Query(...),
    session: AsyncSession = Depends(get_session),
):
    question = (await session.execute(
        select(Question).where(Question.id == question_id)
    )).scalar_one_or_none()

    if not question:
        raise HTTPException(status_code=404, detail="Question not found")

    is_correct = data.answer.strip().lower() == question.correct_answer.strip().lower()

    return AnswerCheckResult(
        is_correct=is_correct,
        correct_answer=question.correct_answer,
        explanation=question.explanation,
        points_earned=question.points if is_correct else 0,
    )