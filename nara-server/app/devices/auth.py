"""Authentication for direct HTTP requests made by physical NARA devices."""
import json
import secrets

from fastapi import HTTPException

from app.core.config import settings


def require_device_token(device_id: str, token: str | None) -> None:
    if not device_id or not token:
        raise HTTPException(status_code=401, detail="Device authentication required")
    try:
        configured = json.loads(settings.DEVICE_AUTH_TOKENS or "{}")
    except (TypeError, ValueError) as exc:
        raise RuntimeError("DEVICE_AUTH_TOKENS must be valid JSON") from exc
    expected = configured.get(device_id)
    if not isinstance(expected, str) or not secrets.compare_digest(token, expected):
        raise HTTPException(status_code=401, detail="Invalid device credentials")


def is_device_authenticated(device_id: str, token: str | None) -> bool:
    """Validate an MQTT device token when that device is configured.

    An empty token map preserves local anonymous-development behavior. Once a
    device is listed in DEVICE_AUTH_TOKENS, every inbound MQTT event for it
    must include the matching token.
    """
    try:
        configured = json.loads(settings.DEVICE_AUTH_TOKENS or "{}")
    except (TypeError, ValueError) as exc:
        raise RuntimeError("DEVICE_AUTH_TOKENS must be valid JSON") from exc
    expected = configured.get(device_id)
    if expected is None:
        return not configured and settings.APP_ENV != "production"
    return isinstance(token, str) and secrets.compare_digest(token, expected)
