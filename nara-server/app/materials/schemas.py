from pydantic import BaseModel
from typing import Optional
from datetime import datetime


class MaterialItem(BaseModel):
    id: int
    title: str
    subject: str
    education_level: str
    grade: int
    mode: str
    summary: Optional[str] = None
    keywords: Optional[str] = None
    order: int
    is_active: bool
    created_at: datetime
    updated_at: datetime

    model_config = {"from_attributes": True}


class MaterialDetail(MaterialItem):
    content: str


class MaterialListResponse(BaseModel):
    total: int
    page: int
    page_size: int
    items: list[MaterialItem]
