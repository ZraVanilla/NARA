from datetime import datetime, timedelta, timezone
from typing import Optional
import uuid
import json

from app.core.config import settings
from app.core.redis import get_redis
from app.core.security import create_access_token


REFRESH_TOKEN_EXPIRE_DAYS = 7
SESSION_PREFIX = "nara:session:"
REFRESH_PREFIX = "nara:refresh:"
BLACKLIST_PREFIX = "nara:blacklist:"


async def create_session(user_id: int, role: str) -> dict:
    """Create access + refresh tokens, store in Redis."""
    redis = await get_redis()

    access_token = create_access_token({"sub": str(user_id), "role": role})
    refresh_token = str(uuid.uuid4())

    session_data = {
        "user_id": user_id,
        "role": role,
        "created_at": datetime.now(timezone.utc).isoformat(),
    }

    # Store session
    await redis.setex(
        f"{SESSION_PREFIX}{user_id}",
        settings.JWT_EXPIRE_MINUTES * 60,
        json.dumps(session_data),
    )

    # Store refresh token → user_id mapping
    await redis.setex(
        f"{REFRESH_PREFIX}{refresh_token}",
        REFRESH_TOKEN_EXPIRE_DAYS * 86400,
        str(user_id),
    )

    return {
        "access_token": access_token,
        "refresh_token": refresh_token,
        "token_type": "bearer",
    }


async def refresh_access_token(refresh_token: str) -> Optional[str]:
    """Validate refresh token, issue new access token."""
    redis = await get_redis()

    user_id_str = await redis.get(f"{REFRESH_PREFIX}{refresh_token}")
    if not user_id_str:
        return None

    user_id = int(user_id_str)
    session_raw = await redis.get(f"{SESSION_PREFIX}{user_id}")
    if not session_raw:
        return None

    session = json.loads(session_raw)
    new_token = create_access_token({"sub": str(user_id), "role": session["role"]})

    # Extend session
    await redis.expire(f"{SESSION_PREFIX}{user_id}", settings.JWT_EXPIRE_MINUTES * 60)

    # Rotate refresh token
    await redis.delete(f"{REFRESH_PREFIX}{refresh_token}")
    new_refresh = str(uuid.uuid4())
    await redis.setex(
        f"{REFRESH_PREFIX}{new_refresh}",
        REFRESH_TOKEN_EXPIRE_DAYS * 86400,
        str(user_id),
    )

    return new_token, new_refresh


async def revoke_session(user_id: int) -> None:
    """Revoke all tokens for a user."""
    redis = await get_redis()

    # Get all refresh tokens for this user
    session_raw = await redis.get(f"{SESSION_PREFIX}{user_id}")
    await redis.delete(f"{SESSION_PREFIX}{user_id}")

    # Also blacklist current JWT access tokens
    # In production, store JTI in blacklist set
    await redis.sadd(f"{BLACKLIST_PREFIX}users", str(user_id))
    await redis.expire(f"{BLACKLIST_PREFIX}users", settings.JWT_EXPIRE_MINUTES * 60)


async def refresh_token_pair(refresh_token: str) -> Optional[dict]:
    """Full refresh: new access + new refresh token."""
    result = await refresh_access_token(refresh_token)
    if not result:
        return None
    new_token, new_refresh = result
    return {
        "access_token": new_token,
        "refresh_token": new_refresh,
        "token_type": "bearer",
    }
