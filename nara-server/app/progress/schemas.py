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


class ProgressSummary(BaseModel):
    total_materials: int
    completed: int
    average_score: Optional[float] = None
    by_subject: dict[str, dict]  # subject → {completed, total, avg_score}
    streak: int = 0


class ProgressListResponse(BaseModel):
    total: int
    items: list[ProgressItem]
