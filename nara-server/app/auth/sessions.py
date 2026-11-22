from datetime import datetime, timedelta, timezone
from typing import Optional
import uuid
import json

from app.core.redis import get_redis
from app.core.security import create_access_token


REFRESH_TOKEN_EXPIRE_DAYS = 7
SESSION_PREFIX = "nara:session:"
REFRESH_PREFIX = "nara:refresh:"
USER_SESSIONS_PREFIX = "nara:user-sessions:"
AUTH_GENERATION_PREFIX = "nara:auth-generation:"
REVOKED_SESSION_PREFIX = "nara:revoked-session:"

CLAIM_REFRESH_SCRIPT = """
local value = redis.call('GET', KEYS[1])
if not value or string.sub(value, 1, 5) == 'used:' then
    return nil
end
redis.call('SETEX', KEYS[1], 300, 'used:' .. value)
return value
"""


def _session_ttl() -> int:
    return REFRESH_TOKEN_EXPIRE_DAYS * 86400


async def _get_auth_generation(redis, user_id: int) -> int:
    raw_generation = await redis.get(f"{AUTH_GENERATION_PREFIX}{user_id}")
    try:
        return int(raw_generation or 0)
    except (TypeError, ValueError):
        return -1


async def create_session(user_id: int, role: str) -> dict:
    """Create access + refresh tokens, store in Redis."""
    redis = await get_redis()

    session_id = str(uuid.uuid4())
    refresh_token = str(uuid.uuid4())
    auth_generation = await _get_auth_generation(redis, user_id)
    access_token = create_access_token(
        {
            "sub": str(user_id),
            "role": role,
            "sid": session_id,
            "auth_generation": auth_generation,
        }
    )

    session_data = {
        "user_id": user_id,
        "role": role,
        "refresh_token": refresh_token,
        "auth_generation": auth_generation,
        "created_at": datetime.now(timezone.utc).isoformat(),
    }

    await redis.setex(
        f"{SESSION_PREFIX}{session_id}",
        _session_ttl(),
        json.dumps(session_data),
    )
    await redis.setex(
        f"{REFRESH_PREFIX}{refresh_token}",
        _session_ttl(),
        session_id,
    )
    await redis.sadd(f"{USER_SESSIONS_PREFIX}{user_id}", session_id)
    await redis.expire(f"{USER_SESSIONS_PREFIX}{user_id}", _session_ttl())

    return {
        "access_token": access_token,
        "refresh_token": refresh_token,
        "token_type": "bearer",
    }


async def refresh_access_token(refresh_token: str) -> Optional[tuple[str, str]]:
    """Validate refresh token, issue new access token."""
    redis = await get_redis()

    # Keep a short tombstone so logout can still resolve a concurrently rotating token.
    session_id = await redis.eval(
        CLAIM_REFRESH_SCRIPT,
        1,
        f"{REFRESH_PREFIX}{refresh_token}",
    )
    if not session_id:
        return None
    if await redis.get(f"{REVOKED_SESSION_PREFIX}{session_id}"):
        return None

    session_raw = await redis.get(f"{SESSION_PREFIX}{session_id}")
    if not session_raw:
        return None

    try:
        session = json.loads(session_raw)
        user_id = int(session["user_id"])
        role = session["role"]
        auth_generation = int(session["auth_generation"])
    except (KeyError, TypeError, ValueError, json.JSONDecodeError):
        await redis.delete(f"{SESSION_PREFIX}{session_id}")
        return None

    if session.get("refresh_token") != refresh_token:
        return None
    if auth_generation != await _get_auth_generation(redis, user_id):
        await redis.delete(f"{SESSION_PREFIX}{session_id}")
        return None

    new_token = create_access_token(
        {
            "sub": str(user_id),
            "role": role,
            "sid": session_id,
            "auth_generation": auth_generation,
        }
    )

    new_refresh = str(uuid.uuid4())
    session["refresh_token"] = new_refresh
    session["refreshed_at"] = datetime.now(timezone.utc).isoformat()

    await redis.setex(
        f"{SESSION_PREFIX}{session_id}",
        _session_ttl(),
        json.dumps(session),
    )
    await redis.setex(
        f"{REFRESH_PREFIX}{new_refresh}",
        _session_ttl(),
        session_id,
    )
    await redis.sadd(f"{USER_SESSIONS_PREFIX}{user_id}", session_id)
    await redis.expire(f"{USER_SESSIONS_PREFIX}{user_id}", _session_ttl())

    return new_token, new_refresh


async def is_session_active(user_id: int, session_id: str) -> bool:
    """Return whether an access token still belongs to an active session."""
    redis = await get_redis()
    if await redis.get(f"{REVOKED_SESSION_PREFIX}{session_id}"):
        return False
    session_raw = await redis.get(f"{SESSION_PREFIX}{session_id}")
    if not session_raw:
        return False

    try:
        session = json.loads(session_raw)
        session_generation = int(session["auth_generation"])
        return (
            int(session["user_id"]) == user_id
            and session_generation == await _get_auth_generation(redis, user_id)
        )
    except (KeyError, TypeError, ValueError, json.JSONDecodeError):
        return False


async def revoke_refresh_session(refresh_token: str) -> None:
    """Revoke the single session identified by a refresh token."""
    redis = await get_redis()
    session_mapping = await redis.get(f"{REFRESH_PREFIX}{refresh_token}")
    if not session_mapping:
        return
    session_id = session_mapping.removeprefix("used:")

    session_key = f"{SESSION_PREFIX}{session_id}"
    # Set this first so a refresh already in flight can never reactivate the SID.
    await redis.setex(
        f"{REVOKED_SESSION_PREFIX}{session_id}",
        _session_ttl(),
        "1",
    )
    session_raw = await redis.get(session_key)
    if not session_raw:
        await redis.delete(f"{REFRESH_PREFIX}{refresh_token}")
        return

    try:
        session = json.loads(session_raw)
        user_id = int(session["user_id"])
    except (KeyError, TypeError, ValueError, json.JSONDecodeError):
        await redis.delete(f"{REFRESH_PREFIX}{refresh_token}")
        await redis.delete(session_key)
        return

    await redis.delete(f"{REFRESH_PREFIX}{refresh_token}")
    current_refresh = session.get("refresh_token")
    if current_refresh:
        await redis.delete(f"{REFRESH_PREFIX}{current_refresh}")
    await redis.delete(session_key)
    await redis.srem(f"{USER_SESSIONS_PREFIX}{user_id}", session_id)


async def revoke_session(user_id: int) -> None:
    """Revoke all tokens for a user."""
    redis = await get_redis()

    # Increment first so an in-flight refresh cannot recreate an active session.
    await redis.incr(f"{AUTH_GENERATION_PREFIX}{user_id}")
    user_sessions_key = f"{USER_SESSIONS_PREFIX}{user_id}"
    session_ids = await redis.smembers(user_sessions_key)
    for session_id in session_ids:
        session_key = f"{SESSION_PREFIX}{session_id}"
        session_raw = await redis.get(session_key)
        if session_raw:
            try:
                refresh_token = json.loads(session_raw).get("refresh_token")
            except (TypeError, json.JSONDecodeError):
                refresh_token = None
            if refresh_token:
                await redis.delete(f"{REFRESH_PREFIX}{refresh_token}")
        await redis.delete(session_key)

    await redis.delete(user_sessions_key)
    # Remove the pre-session-ID key left by older deployments.
    await redis.delete(f"{SESSION_PREFIX}{user_id}")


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
