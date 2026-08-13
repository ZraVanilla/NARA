"""Seed materials data into NARA database."""
import json
import asyncio
from pathlib import Path

from sqlalchemy import select

from app.core.database import AsyncSessionLocal
from app.education.models import Material, UserProgress

SEED_FILE = Path(__file__).parent / "materials.json"


async def seed_materials(clear_existing: bool = False):
    """Import materials from JSON into database."""
    if not SEED_FILE.exists():
        print(f"ERROR: Seed file not found: {SEED_FILE}")
        return

    with open(SEED_FILE, "r", encoding="utf-8") as f:
        materials_data = json.load(f)

    print(f"Found {len(materials_data)} materials in seed file")

    async with AsyncSessionLocal() as session:
        if clear_existing:
            from sqlalchemy import delete
            await session.execute(delete(Material))
            await session.execute(delete(UserProgress))
            print("Cleared existing materials & progress")

        inserted = 0
        for m in materials_data:
            material = Material(
                title=m["title"],
                subject=m["subject"],
                education_level=m["education_level"],
                grade=m["grade"],
                mode=m["mode"],
                content=m["content"],
                summary=m.get("summary"),
                keywords=m.get("keywords"),
                order=m.get("order", 0),
                is_active=m.get("is_active", True),
            )
            session.add(material)
            inserted += 1

        await session.commit()
        print(f"Seeded {inserted} materials successfully")

        # Verify
        result = await session.execute(select(Material.id))
        total = len(result.scalars().all())
        print(f"Total materials in database: {total}")
