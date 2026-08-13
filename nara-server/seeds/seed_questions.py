"""Seed questions from seed_questions.json into database."""
import asyncio
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from sqlalchemy import select
from sqlalchemy.ext.asyncio import AsyncSession, create_async_engine
from app.core.config import settings
from app.practice.models import Question, QuestionType, Difficulty

async def seed(clear: bool = False):
    engine = create_async_engine(settings.DATABASE_URL.replace("+asyncpg", "+asyncpg"), echo=False)

    async with engine.begin() as conn:
        if clear:
            await conn.execute(Question.__table__.delete())

        json_path = Path(__file__).parent.parent / "app" / "practice" / "seed_questions.json"
        with open(json_path, "r", encoding="utf-8") as f:
            questions = json.load(f)

        for q in questions:
            question = Question(
                material_id=q["material_id"],
                question_type=QuestionType(q["question_type"]),
                difficulty=Difficulty(q.get("difficulty", "medium")),
                question_text=q["question_text"],
                options=q.get("options"),
                correct_answer=q["correct_answer"],
                explanation=q.get("explanation"),
                points=q.get("points", 10),
                order=q.get("order", 0),
            )
            await conn.execute(Question.__table__.insert(), [
                {
                    "material_id": question.material_id,
                    "question_type": question.question_type.value,
                    "difficulty": question.difficulty.value,
                    "question_text": question.question_text,
                    "options": question.options,
                    "correct_answer": question.correct_answer,
                    "explanation": question.explanation,
                    "points": question.points,
                    "order": question.order,
                }
            ])

    print("Seed questions done.")

if __name__ == "__main__":
    asyncio.run(seed(clear="--clear" in sys.argv))
