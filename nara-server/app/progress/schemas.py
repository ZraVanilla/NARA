from pydantic import BaseModel
from typing import Optional
from datetime import datetime


class ProgressStart(BaseModel):
    material_id: int


class ProgressUpdate(BaseModel):
    completed: Optional[bool] = None
    score: Optional[int] = None


class ProgressItem(BaseModel):
    id: int
    material_id: int
    material_title: Optional[str] = None
    completed: bool
    score: Optional[int] = None
    attempts: int
    completed_at: Optional[datetime] = None
    created_at: datetime
    updated_at: datetime


class BadgeItem(BaseModel):
    id: str
    title: str
    description: str
    unlocked: bool


class ProgressSummary(BaseModel):
    total_materials: int
    completed: int
    average_score: Optional[float] = None
    by_subject: dict[str, dict]  # subject -> {completed, total, avg_score}
    streak: int = 0
    xp: int = 0
    level: int = 1
    next_level_xp: int = 100
    rank_title: str = "Pemula Koding"
    badges: list[BadgeItem] = []


class LeaderboardEntry(BaseModel):
    rank: int
    user_id: int
    name: str
    education_level: Optional[str] = None
    xp: int
    level: int
    is_me: bool = False


class ProgressListResponse(BaseModel):
    total: int
    items: list[ProgressItem]
