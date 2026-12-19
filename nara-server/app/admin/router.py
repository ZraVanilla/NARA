from __future__ import annotations

import os
import time
from datetime import datetime, timezone
from pathlib import Path

from fastapi import APIRouter, Depends
from sqlalchemy import func, select, text
from sqlalchemy.ext.asyncio import AsyncSession

from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User, UserRole
from app.core.config import settings
from app.core.database import get_session
from app.core.redis import get_redis
from app.devices.models import Device, DeviceStatus
from app.education.models import Material
from app.mqtt.client import mqtt_service
from app.practice.models import Question

router = APIRouter(prefix="/api/v1/admin", tags=["admin"])


@router.get("/health")
async def get_system_health(
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    """Comprehensive system health & telemetry monitor for NARA infrastructure."""
    # 1. PostgreSQL check + stats
    db_ok = False
    db_latency_ms = None
    counts = {"users": 0, "materials": 0, "questions": 0, "devices_total": 0, "devices_online": 0}
    t0 = time.perf_counter()
    try:
        await session.execute(text("SELECT 1"))
        db_latency_ms = round((time.perf_counter() - t0) * 1000, 1)
        db_ok = True
        counts["users"] = int((await session.execute(select(func.count(User.id)))).scalar() or 0)
        counts["materials"] = int(
            (await session.execute(select(func.count(Material.id)).where(Material.is_active == True))).scalar() or 0
        )
        counts["questions"] = int((await session.execute(select(func.count(Question.id)))).scalar() or 0)
        counts["devices_total"] = int((await session.execute(select(func.count(Device.id)))).scalar() or 0)
        counts["devices_online"] = int(
            (await session.execute(
                select(func.count(Device.id)).where(Device.status == DeviceStatus.ONLINE)
            )).scalar() or 0
        )
    except Exception:
        db_ok = False

    # 2. Redis check
    redis_ok = False
    redis_latency_ms = None
    t1 = time.perf_counter()
    try:
        r = await get_redis()
        if r is not None:
            await r.ping()
            redis_latency_ms = round((time.perf_counter() - t1) * 1000, 1)
            redis_ok = True
    except Exception:
        redis_ok = False

    # 3. MQTT HiveMQ check
    mqtt_connected = bool(mqtt_service.client and mqtt_service.client.is_connected())

    # 4. AI Provider Pool summary (never expose secrets)
    primary_keys = [k.strip() for k in (settings.AI_API_KEY or "").split(",") if k.strip()]
    fallback_keys = [k.strip() for k in (getattr(settings, "AI_FALLBACK_API_KEY", "") or "").split(",") if k.strip()]
    fallback2_keys = [k.strip() for k in (getattr(settings, "AI_FALLBACK2_API_KEY", "") or "").split(",") if k.strip()]

    # 5. TTS cache disk stats
    tts_dir = Path("/app/static/tts") if Path("/app/static/tts").exists() else Path("static/tts")
    tts_files = 0
    tts_size_mb = 0.0
    if tts_dir.exists():
        total_bytes = 0
        for f in tts_dir.iterdir():
            if f.is_file():
                tts_files += 1
                total_bytes += f.stat().st_size
        tts_size_mb = round(total_bytes / (1024 * 1024), 2)

    overall = "healthy" if (db_ok and mqtt_connected) else ("degraded" if db_ok else "down")
    is_admin = current_user.role == UserRole.ADMIN

    return {
        "status": overall,
        "env": settings.APP_ENV if is_admin else "production",
        "checked_at": datetime.now(timezone.utc).isoformat(),
        "services": {
            "database": {"ok": db_ok, "latency_ms": db_latency_ms},
            "redis": {"ok": redis_ok, "latency_ms": redis_latency_ms},
            "mqtt": {
                "ok": mqtt_connected,
                "host": settings.MQTT_HOST if is_admin else "broker",
                "port": settings.MQTT_PORT if is_admin else 1883,
            },
        },
        "ai": {
            "provider": settings.AI_PROVIDER,
            "model": settings.AI_MODEL,
            "primary_key_count": len(primary_keys) if is_admin else 1,
            "fallback_configured": bool(fallback_keys or fallback2_keys),
        },
        "storage": {
            "tts_cache_files": tts_files if is_admin else 0,
            "tts_cache_mb": tts_size_mb if is_admin else 0.0,
        },
        "stats": {
            "users": counts["users"] if is_admin else 0,
            "materials": counts["materials"],
            "questions": counts["questions"],
            "devices_total": counts["devices_total"],
            "devices_online": counts["devices_online"],
        },
    }
