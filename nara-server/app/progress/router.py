from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func, and_

from app.core.database import get_session
from app.education.models import Material, UserProgress
from app.practice.models import PracticeSession
from app.coding_lab.models import CodingLabSubmission
from app.ai.models import AIConversation
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.progress.schemas import (
    BadgeItem, LeaderboardEntry, ProgressStart, ProgressUpdate, ProgressItem, ProgressSummary, ProgressListResponse,
)
from datetime import datetime, timezone, timedelta

router = APIRouter(prefix="/api/v1/progress", tags=["progress"])


def _rank_for_xp(xp: int) -> str:
    if xp >= 1000:
        return "Master AI NARA"
    if xp >= 500:
        return "Arsitek Logika"
    if xp >= 200:
        return "Penjelajah Algoritma"
    return "Pemula Koding"


def _compute_streak_dates(dates: set) -> int:
    if not dates:
        return 0
    today = datetime.now(timezone.utc).date()
    cursor = today if today in dates else today - timedelta(days=1)
    streak = 0
    while cursor in dates:
        streak += 1
        cursor -= timedelta(days=1)
    return streak


def _compute_streak(rows) -> int:
    """Count consecutive days (ending today or yesterday) the user completed at least one material."""
    days = {p.completed_at.date() for p in rows if p.completed and p.completed_at}
    return _compute_streak_dates(days)


@router.get("/summary", response_model=ProgressSummary)
async def get_progress_summary(
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    # All active materials count
    total_materials = (await session.execute(
        select(func.count(Material.id)).where(Material.is_active == True)
    )).scalar()

    # User's progress
    user_progress_rows = (await session.execute(
        select(UserProgress).where(UserProgress.user_id == current_user.id)
    )).scalars().all()

    completed = len([p for p in user_progress_rows if p.completed])
    scores = [p.score for p in user_progress_rows if p.score is not None]
    avg_score = round(sum(scores) / len(scores), 1) if scores else None

    # By subject breakdown
    # Get all materials to cross-reference
    all_materials = (await session.execute(
        select(Material).where(Material.is_active == True)
    )).scalars().all()

    by_subject: dict[str, dict] = {}
    for m in all_materials:
        if m.subject not in by_subject:
            by_subject[m.subject] = {"completed": 0, "total": 0, "avg_score": None}
        by_subject[m.subject]["total"] += 1

    progress_map = {p.material_id: p for p in user_progress_rows}
    for m in all_materials:
        if m.id in progress_map and progress_map[m.id].completed:
            by_subject[m.subject]["completed"] += 1

    # Per subject average
    for subj in by_subject:
        subj_scores = []
        for m in all_materials:
            if m.subject == subj and m.id in progress_map:
                p = progress_map[m.id]
                if p.score is not None:
                    subj_scores.append(p.score)
        if subj_scores:
            by_subject[subj]["avg_score"] = round(sum(subj_scores) / len(subj_scores), 1)

    # Gamification signals across Web & Console activities
    practice_rows = (await session.execute(
        select(PracticeSession).where(PracticeSession.user_id == current_user.id)
    )).scalars().all()
    coding_count = int((await session.execute(
        select(func.count(CodingLabSubmission.id)).where(CodingLabSubmission.user_id == current_user.id)
    )).scalar() or 0)
    ai_conv_count = int((await session.execute(
        select(func.count(AIConversation.id)).where(AIConversation.user_id == current_user.id)
    )).scalar() or 0)

    practice_done = [s for s in practice_rows if s.completed_at is not None]
    high_score_sessions = [s for s in practice_done if (s.score or 0) >= 80]

    # Combine active dates across materials & practice for streak
    active_days = {p.completed_at.date() for p in user_progress_rows if p.completed and p.completed_at}
    for s in practice_rows:
        dt = s.completed_at or s.started_at
        if dt:
            active_days.add(dt.date())
    streak = _compute_streak_dates(active_days)

    xp = (
        completed * 25
        + len(practice_done) * 15
        + len(high_score_sessions) * 25
        + coding_count * 30
        + ai_conv_count * 10
    )
    level = 1 + (xp // 100)
    next_level_xp = level * 100
    rank_title = _rank_for_xp(xp)

    badges = [
        BadgeItem(
            id="first_step",
            title="Langkah Pertama",
            description="Selesaikan minimal 1 materi belajar",
            unlocked=completed >= 1,
        ),
        BadgeItem(
            id="quiz_challenger",
            title="Pejuang Kuis",
            description="Selesaikan minimal 3 sesi latihan",
            unlocked=len(practice_done) >= 3,
        ),
        BadgeItem(
            id="ace_score",
            title="Skor Cemerlang",
            description="Raih skor latihan minimal 80%",
            unlocked=len(high_score_sessions) >= 1 or (avg_score is not None and avg_score >= 80),
        ),
        BadgeItem(
            id="young_coder",
            title="Coder Muda",
            description="Kirim kode pertamamu di Coding Lab",
            unlocked=coding_count >= 1,
        ),
        BadgeItem(
            id="ai_explorer",
            title="Sahabat AI",
            description="Berinteraksi dengan NARA AI Tutor",
            unlocked=ai_conv_count >= 1,
        ),
        BadgeItem(
            id="streak_3",
            title="Api Konsisten",
            description="Pertahankan streak belajar 3 hari berturut-turut",
            unlocked=streak >= 3,
        ),
    ]

    return ProgressSummary(
        total_materials=total_materials,
        completed=completed,
        average_score=avg_score,
        by_subject=by_subject,
        streak=streak,
        xp=xp,
        level=level,
        next_level_xp=next_level_xp,
        rank_title=rank_title,
        badges=badges,
    )


@router.get("/leaderboard", response_model=list[LeaderboardEntry])
async def get_leaderboard(
    limit: int = Query(5, ge=1, le=20),
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    """Top students ranked by cross-device learning XP."""
    users = (await session.execute(
        select(User).where(User.is_active == True)
    )).scalars().all()

    mat_counts = dict((await session.execute(
        select(UserProgress.user_id, func.count(UserProgress.id))
        .where(UserProgress.completed == True)
        .group_by(UserProgress.user_id)
    )).all())
    prac_counts = dict((await session.execute(
        select(PracticeSession.user_id, func.count(PracticeSession.id))
        .where(PracticeSession.completed_at.is_not(None))
        .group_by(PracticeSession.user_id)
    )).all())
    code_counts = dict((await session.execute(
        select(CodingLabSubmission.user_id, func.count(CodingLabSubmission.id))
        .group_by(CodingLabSubmission.user_id)
    )).all())
    ai_counts = dict((await session.execute(
        select(AIConversation.user_id, func.count(AIConversation.id))
        .group_by(AIConversation.user_id)
    )).all())

    scored = []
    for u in users:
        xp = (
            int(mat_counts.get(u.id, 0)) * 25
            + int(prac_counts.get(u.id, 0)) * 15
            + int(code_counts.get(u.id, 0)) * 30
            + int(ai_counts.get(u.id, 0)) * 10
        )
        scored.append((xp, u))

    scored.sort(key=lambda item: (-item[0], item[1].id))
    result: list[LeaderboardEntry] = []
    for idx, (xp, u) in enumerate(scored[:limit], start=1):
        result.append(LeaderboardEntry(
            rank=idx,
            user_id=u.id,
            name=u.name,
            education_level=u.education_level,
            xp=xp,
            level=1 + (xp // 100),
            is_me=(u.id == current_user.id),
        ))
    return result


@router.get("", response_model=ProgressListResponse)
async def list_my_progress(
    subject: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    rows = (await session.execute(
        select(UserProgress, Material.title)
        .join(Material, UserProgress.material_id == Material.id)
        .where(UserProgress.user_id == current_user.id)
        .order_by(UserProgress.updated_at.desc())
    )).all()

    if subject:
        rows = [
            (p, t) for p, t in rows
            if subject is None  # skip filter if none
        ]
        # Re-query with subject filter
        rows = (await session.execute(
            select(UserProgress, Material.title)
            .join(Material, UserProgress.material_id == Material.id)
            .where(
                UserProgress.user_id == current_user.id,
                Material.subject == subject,
            )
            .order_by(UserProgress.updated_at.desc())
        )).all()

    items = []
    for p, title in rows:
        items.append(ProgressItem(
            id=p.id,
            material_id=p.material_id,
            material_title=title,
            completed=p.completed,
            score=p.score,
            attempts=p.attempts,
            completed_at=p.completed_at,
            created_at=p.created_at,
            updated_at=p.updated_at,
        ))

    return ProgressListResponse(total=len(items), items=items)


@router.post("/start", response_model=ProgressItem, status_code=201)
async def start_material(
    data: ProgressStart,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    # Check material exists
    material = (await session.execute(
        select(Material).where(Material.id == data.material_id, Material.is_active == True)
    )).scalar_one_or_none()
    if not material:
        raise HTTPException(status_code=404, detail="Material not found")

    # Check if already started
    existing = (await session.execute(
        select(UserProgress).where(
            UserProgress.user_id == current_user.id,
            UserProgress.material_id == data.material_id,
        )
    )).scalar_one_or_none()

    if existing:
        return ProgressItem(
            id=existing.id,
            material_id=existing.material_id,
            material_title=material.title,
            completed=existing.completed,
            score=existing.score,
            attempts=existing.attempts,
            completed_at=existing.completed_at,
            created_at=existing.created_at,
            updated_at=existing.updated_at,
        )

    progress = UserProgress(
        user_id=current_user.id,
        material_id=data.material_id,
        attempts=1,
    )
    session.add(progress)
    await session.flush()
    await session.refresh(progress)

    return ProgressItem(
        id=progress.id,
        material_id=progress.material_id,
        material_title=material.title,
        completed=False,
        score=None,
        attempts=1,
        completed_at=None,
        created_at=progress.created_at,
        updated_at=progress.updated_at,
    )


@router.patch("/{material_id}", response_model=ProgressItem)
async def update_progress(
    material_id: int,
    data: ProgressUpdate,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    progress = (await session.execute(
        select(UserProgress).where(
            UserProgress.user_id == current_user.id,
            UserProgress.material_id == material_id,
        )
    )).scalar_one_or_none()

    if not progress:
        raise HTTPException(status_code=404, detail="Progress not found. Start this material first.")

    material = (await session.execute(
        select(Material).where(Material.id == material_id)
    )).scalar_one_or_none()

    if data.completed is not None:
        progress.completed = data.completed
        if data.completed:
            progress.completed_at = datetime.now(timezone.utc)
    if data.score is not None:
        progress.score = data.score
        progress.attempts += 1

    session.add(progress)
    await session.flush()
    await session.refresh(progress)

    if data.completed is True:
        from app.devices.companion import build_reaction_text, speak_to_user_devices
        await speak_to_user_devices(
            session,
            current_user.id,
            build_reaction_text(
                "material_completed",
                user_name=current_user.name,
                topic=material.title if material else None,
            ),
            force=True,
        )

    return ProgressItem(
        id=progress.id,
        material_id=progress.material_id,
        material_title=material.title if material else None,
        completed=progress.completed,
        score=progress.score,
        attempts=progress.attempts,
        completed_at=progress.completed_at,
        created_at=progress.created_at,
        updated_at=progress.updated_at,
    )
