from pydantic import BaseModel, EmailStr
from typing import Optional
from datetime import datetime
from app.auth.models import UserRole


class UserCreate(BaseModel):
    name: str
    email: EmailStr
    password: str
    role: UserRole = UserRole.STUDENT
    education_level: Optional[str] = None
    grade: Optional[int] = None


class UserUpdate(BaseModel):
    name: Optional[str] = None
    email: Optional[EmailStr] = None
    role: Optional[UserRole] = None
    education_level: Optional[str] = None
    grade: Optional[int] = None
    is_active: Optional[bool] = None


class UserDetail(BaseModel):
    id: int
    name: str
    email: str
    role: str
    education_level: Optional[str]
    grade: Optional[int]
    is_active: bool
    created_at: datetime
    updated_at: datetime

    model_config = {"from_attributes": True}


class UserListResponse(BaseModel):
    total: int
    page: int
    page_size: int
    items: list[UserDetail]
