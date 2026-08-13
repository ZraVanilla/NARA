"""Seed all NARA data into database.

Usage:
    python seeds/run.py [--clear]
"""

import asyncio
import argparse
from pathlib import Path

import seeds.seed_materials as materials_seeder
import seeds.seed_coding_lab as coding_lab_seeder
import seeds.seed_questions as questions_seeder


async def seed_all(clear: bool = False):
    print("=" * 50)
    print("NARA Database Seeding")
    print("=" * 50)

    await materials_seeder.seed_materials(clear_existing=clear)
    await coding_lab_seeder.seed()
    await questions_seeder.seed(clear=clear)

    print("=" * 50)
    print("Seeding complete!")
    print("=" * 50)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Seed all NARA database tables")
    parser.add_argument("--clear", action="store_true", help="Clear existing data before seeding")
    args = parser.parse_args()
    asyncio.run(seed_all(clear=args.clear))
