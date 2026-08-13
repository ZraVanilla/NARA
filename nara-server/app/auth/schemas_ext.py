from pydantic import BaseModel, EmailStr
from typing import Optional
from app.auth.schemas import UserResponse


class RefreshRequest(BaseModel):
    refresh_token: str


class TokenPairResponse(BaseModel):
    access_token: str
    refresh_token: str
    token_type: str = "bearer"
    user: Optional[UserResponse] = None


class PasswordChangeRequest(BaseModel):
    old_password: str
    new_password: str


class PasswordResetRequest(BaseModel):
    email: EmailStr


class PasswordResetConfirm(BaseModel):
    token: str
    new_password: str


class UserUpdateProfile(BaseModel):
    name: Optional[str] = None
    education_level: Optional[str] = None
    grade: Optional[int] = None


class GoogleLoginRequest(BaseModel):
    credential: str
