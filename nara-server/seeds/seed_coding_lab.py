"""Seed coding_lab_exercises table."""
import json
import asyncio
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from sqlalchemy import select
from app.core.database import AsyncSessionLocal
from app.coding_lab.models import CodingLabExercise, CodeLanguage


async def seed():
    seed_path = Path(__file__).with_name("seed_coding_lab.json")
    if not seed_path.exists():
        print(f"[SKIP] {seed_path} not found")
        return

    exercises = json.loads(seed_path.read_text(encoding="utf-8"))

    async with AsyncSessionLocal() as session:
        for ex in exercises:
            existing = (await session.execute(
                select(CodingLabExercise).where(
                    CodingLabExercise.title == ex["title"],
                    CodingLabExercise.subject == ex["subject"],
                )
            )).scalar_one_or_none()

            if existing:
                print(f"[EXISTS] {ex['title']}")
                continue

            new = CodingLabExercise(
                subject=ex["subject"],
                education_level=ex["education_level"],
                title=ex["title"],
                description=ex["description"],
                language=CodeLanguage(ex["language"]),
                starter_code=ex.get("starter_code", ""),
                test_cases=ex.get("test_cases", "[]"),
                expected_output=ex.get("expected_output", ""),
                points=ex["points"],
                order=ex["order"],
            )
            session.add(new)
            print(f"[INSERT] {ex['title']}")

        await session.commit()
    print("[DONE] Coding lab exercises seeded")


if __name__ == "__main__":
    asyncio.run(seed())
