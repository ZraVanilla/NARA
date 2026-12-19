from contextlib import asynccontextmanager
from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
import os
from sqlalchemy import text

from app.core.config import settings
from app.core.database import engine, Base
from app.core.logging import setup_logging
from app.auth.router import router as auth_router
from app.users.router import router as users_router
from app.materials.router import router as materials_router
from app.materials.book_reader import router as book_reader_router
from app.progress.router import router as progress_router
from app.practice.router import router as practice_router
from app.devices.router import router as devices_router
from app.devices.voice import router as devices_voice_router
from app.devices.learn import router as devices_learn_router
from app.ai.router import router as ai_router
from app.websocket.router import router as ws_router
from app.coding_lab.router import router as coding_lab_router
from app.admin.router import router as admin_router
from app.media.router import router as media_router
from app.auth.models import User  # noqa: F401
from app.education.models import Material, UserProgress  # noqa: F401
from app.practice.models import Question, PracticeSession, PracticeAnswer  # noqa: F401
from app.devices.models import Device, DevicePairing, DeviceCommand  # noqa: F401
from app.ai.models import AIConversation, AIMessage  # noqa: F401
from app.coding_lab.models import CodingLabExercise, CodingLabSubmission  # noqa: F401
from app.mqtt.client import mqtt_service


@asynccontextmanager
async def lifespan(app: FastAPI):
    setup_logging()
    if settings.AUTO_CREATE_SCHEMA:
        async with engine.begin() as conn:
            await conn.run_sync(Base.metadata.create_all)
    from app.mqtt.events import register_events
    from app.mqtt.voice_events import register_voice_events
    register_events()
    register_voice_events()
    await mqtt_service.connect()
    yield
    await mqtt_service.disconnect()
    await engine.dispose()


app = FastAPI(
    title=settings.APP_NAME,
    version="0.1.0",
    docs_url="/docs",
    redoc_url="/redoc",
    lifespan=lifespan,
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=[origin.strip() for origin in settings.CORS_ORIGINS.split(",") if origin.strip()] + ["null"],
    allow_credentials=False,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(auth_router)
app.include_router(users_router)
app.include_router(materials_router)
app.include_router(book_reader_router)
app.include_router(progress_router)
app.include_router(practice_router)
app.include_router(devices_router)
app.include_router(devices_voice_router)
app.include_router(devices_learn_router)
app.include_router(ai_router)
app.include_router(ws_router)
app.include_router(coding_lab_router)
app.include_router(admin_router)
app.include_router(media_router)


@app.get("/health")
async def health_check():
    return {"status": "ok", "app": settings.APP_NAME, "env": settings.APP_ENV}


@app.get("/health/live")
async def health_live():
    return {"status": "alive"}


@app.get("/health/ready")
async def health_ready():
    try:
        from app.core.database import get_session
        async for session in get_session():
            await session.execute(text("SELECT 1"))
            break
        return {"status": "ready", "database": "ok"}
    except Exception:
        raise HTTPException(status_code=503, detail="Database is not ready")


static_dir = "/app/static" if os.path.exists("/app/static") else "static"
website_dir = "/app/static/website" if os.path.exists("/app/static/website") else "static/website"

if os.path.exists(static_dir):
    app.mount("/static", StaticFiles(directory=static_dir), name="static")
if os.path.exists(website_dir):
    app.mount("/", StaticFiles(directory=website_dir, html=True), name="website")

