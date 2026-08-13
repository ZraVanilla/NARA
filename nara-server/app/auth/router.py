from fastapi import APIRouter, Depends, HTTPException, status
from google.auth.transport import requests as google_requests
from google.oauth2 import id_token
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select

from app.core.database import get_session
from app.core.security import hash_password, verify_password, create_access_token
from app.auth.models import User
from app.auth.schemas import UserRegister, UserLogin, UserResponse
from app.auth.schemas_ext import (
    RefreshRequest, TokenPairResponse,
    PasswordChangeRequest, PasswordResetRequest, PasswordResetConfirm,
    UserUpdateProfile,
    GoogleLoginRequest,
)
from app.core.config import settings
from app.auth.sessions import create_session, refresh_token_pair, revoke_session
from app.auth.dependencies import get_current_user_dependency

router = APIRouter(prefix="/api/v1/auth", tags=["auth"])


@router.get("/google/config")
async def google_config():
    return {"client_id": settings.GOOGLE_CLIENT_ID}


@router.post("/register", response_model=TokenPairResponse, status_code=status.HTTP_201_CREATED)
async def register(data: UserRegister, session: AsyncSession = Depends(get_session)):
    exists = await session.execute(select(User).where(User.email == data.email))
    if exists.scalar_one_or_none():
        raise HTTPException(status_code=400, detail="Email already registered")

    user = User(
        name=data.name,
        email=data.email,
        password_hash=hash_password(data.password),
        education_level=data.education_level,
        grade=data.grade,
    )
    session.add(user)
    await session.flush()
    await session.refresh(user)

    tokens = await create_session(user.id, user.role.value)
    return TokenPairResponse(
        access_token=tokens["access_token"],
        refresh_token=tokens["refresh_token"],
        user=UserResponse.model_validate(user),
    )


@router.post("/login", response_model=TokenPairResponse)
async def login(data: UserLogin, session: AsyncSession = Depends(get_session)):
    result = await session.execute(select(User).where(User.email == data.email))
    user = result.scalar_one_or_none()

    if not user or not verify_password(data.password, user.password_hash):
        raise HTTPException(status_code=401, detail="Invalid email or password")

    if not user.is_active:
        raise HTTPException(status_code=403, detail="Account is disabled")

    tokens = await create_session(user.id, user.role.value)
    return TokenPairResponse(
        access_token=tokens["access_token"],
        refresh_token=tokens["refresh_token"],
        user=UserResponse.model_validate(user),
    )


@router.post("/google", response_model=TokenPairResponse)
async def google_login(data: GoogleLoginRequest, session: AsyncSession = Depends(get_session)):
    """Verify a Google Identity Services ID token, then use the normal NARA session."""
    if not settings.GOOGLE_CLIENT_ID:
        raise HTTPException(status_code=503, detail="Google login is not configured on the server")
    try:
        claims = id_token.verify_oauth2_token(
            data.credential,
            google_requests.Request(),
            settings.GOOGLE_CLIENT_ID,
        )
    except ValueError:
        raise HTTPException(status_code=401, detail="Invalid Google login token")

    email = claims.get("email")
    if not email or not claims.get("email_verified"):
        raise HTTPException(status_code=401, detail="Google account email is not verified")

    result = await session.execute(select(User).where(User.email == email))
    user = result.scalar_one_or_none()
    if user is None:
        # Google accounts have no local password; password login still cannot
        # be used unless a local account was explicitly registered.
        user = User(
            name=claims.get("name") or email.split("@", 1)[0],
            email=email,
            password_hash=hash_password(f"google:{claims['sub']}:{settings.JWT_SECRET}"),
        )
        session.add(user)
        await session.flush()
        await session.refresh(user)
    elif not user.is_active:
        raise HTTPException(status_code=403, detail="Account is disabled")

    tokens = await create_session(user.id, user.role.value)
    return TokenPairResponse(
        access_token=tokens["access_token"],
        refresh_token=tokens["refresh_token"],
        user=UserResponse.model_validate(user),
    )


@router.post("/refresh", response_model=TokenPairResponse)
async def refresh(data: RefreshRequest):
    tokens = await refresh_token_pair(data.refresh_token)
    if not tokens:
        raise HTTPException(status_code=401, detail="Invalid or expired refresh token")
    return TokenPairResponse(**tokens)


@router.post("/logout", status_code=status.HTTP_204_NO_CONTENT)
async def logout(current_user: User = Depends(get_current_user_dependency)):
    await revoke_session(current_user.id)


@router.get("/me", response_model=UserResponse)
async def get_current_user(
    current_user: User = Depends(get_current_user_dependency),
):
    return UserResponse.model_validate(current_user)


@router.patch("/me", response_model=UserResponse)
async def update_profile(
    data: UserUpdateProfile,
    current_user: User = Depends(get_current_user_dependency),
    session: AsyncSession = Depends(get_session),
):
    if data.name is not None:
        current_user.name = data.name
    if data.education_level is not None:
        current_user.education_level = data.education_level
    if data.grade is not None:
        current_user.grade = data.grade

    session.add(current_user)
    await session.flush()
    await session.refresh(current_user)
    return UserResponse.model_validate(current_user)


@router.post("/change-password", status_code=status.HTTP_200_OK)
async def change_password(
    data: PasswordChangeRequest,
    current_user: User = Depends(get_current_user_dependency),
    session: AsyncSession = Depends(get_session),
):
    if not verify_password(data.old_password, current_user.password_hash):
        raise HTTPException(status_code=400, detail="Old password is incorrect")

    current_user.password_hash = hash_password(data.new_password)
    session.add(current_user)
    await session.flush()

    # Revoke all existing sessions for security
    await revoke_session(current_user.id)

    return {"message": "Password changed successfully. Please log in again."}


@router.post("/reset-password", status_code=status.HTTP_200_OK)
async def request_password_reset(
    data: PasswordResetRequest,
    session: AsyncSession = Depends(get_session),
):
    result = await session.execute(select(User).where(User.email == data.email))
    user = result.scalar_one_or_none()

    # Always return success to prevent email enumeration
    if user:
        from app.core.security import create_access_token
        import uuid
        from app.core.redis import get_redis
        from datetime import timedelta

        reset_token = uuid.uuid4().hex
        redis = await get_redis()
        await redis.setex(
            f"nara:reset:{reset_token}",
            900,  # 15 minutes
            str(user.id),
        )
        # TODO: Send email with reset link containing token

    return {"message": "If the email exists, a reset link has been sent."}


@router.post("/reset-password/confirm", status_code=status.HTTP_200_OK)
async def confirm_password_reset(
    data: PasswordResetConfirm,
    session: AsyncSession = Depends(get_session),
):
    from app.core.redis import get_redis

    redis = await get_redis()
    user_id_str = await redis.get(f"nara:reset:{data.token}")

    if not user_id_str:
        raise HTTPException(status_code=400, detail="Invalid or expired reset token")

    user_id = int(user_id_str)
    result = await session.execute(select(User).where(User.id == user_id))
    user = result.scalar_one_or_none()

    if not user:
        raise HTTPException(status_code=404, detail="User not found")

    user.password_hash = hash_password(data.new_password)
    session.add(user)
    await session.flush()

    await redis.delete(f"nara:reset:{data.token}")
    await revoke_session(user.id)

    return {"message": "Password reset successfully. Please log in with your new password."}
