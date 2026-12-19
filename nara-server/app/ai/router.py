import os
import tempfile
from pathlib import Path

from fastapi import APIRouter, Depends, HTTPException, UploadFile, File, Query
from fastapi.responses import Response
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.database import get_session
from app.core.config import settings
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.ai.models import AIConversation, AIMessage
from app.ai.provider import chat, transcribe_audio as provider_transcribe, generate_speech as provider_tts, vision_chat, get_available_voices
from app.ai.youtube import search_youtube as provider_search_youtube
from app.ai.schemas import (
    TutorMessage, TutorConversationStart, TutorResponse,
    ConversationListItem, ConversationListResponse, ConversationDetail,
    STTResponse, TTSRequest, VisionRequest, VisionResponse,
)

router = APIRouter(prefix="/api/v1/ai", tags=["ai"])


# ——— Tutor Chat ———


@router.post("/tutor/conversations", response_model=TutorResponse, status_code=201)
async def start_conversation(
    data: TutorConversationStart,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    conv = AIConversation(
        user_id=current_user.id,
        title=data.title or f"Belajar {data.subject.capitalize()} - {data.education_level}",
        education_level=data.education_level,
        subject=data.subject,
    )
    session.add(conv)
    await session.flush()
    await session.refresh(conv)

    return TutorResponse(
        conversation_id=conv.id,
        content=f"Halo! Saya NARA Tutor, siap membantu kamu belajar {data.subject} tingkat {data.education_level}. Ada yang bisa saya bantu?",
        created_at=conv.created_at,
    )


@router.post("/tutor/conversations/{conv_id}/messages", response_model=TutorResponse)
async def send_tutor_message(
    conv_id: int,
    data: TutorMessage,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    conv = (await session.execute(
        select(AIConversation).where(
            AIConversation.id == conv_id,
            AIConversation.user_id == current_user.id,
        )
    )).scalar_one_or_none()

    if not conv:
        raise HTTPException(status_code=404, detail="Conversation not found")

    # Get history
    history = (await session.execute(
        select(AIMessage)
        .where(AIMessage.conversation_id == conv_id)
        .order_by(AIMessage.created_at.asc())
        .limit(20)
    )).scalars().all()

    messages = [{"role": m.role, "content": m.content} for m in history]
    messages.append({"role": "user", "content": data.content})

    # Save user message
    user_msg = AIMessage(conversation_id=conv_id, role="user", content=data.content)
    session.add(user_msg)

    # Call AI
    try:
        reply = await chat(
            messages=messages,
            education_level=conv.education_level or "SD",
            subject=conv.subject or "informatika",
        )
    except Exception as e:
        raise HTTPException(status_code=502, detail=f"AI service error: {str(e)}")

    # Save assistant message
    assistant_msg = AIMessage(conversation_id=conv_id, role="assistant", content=reply)
    session.add(assistant_msg)

    conv.updated_at = func.now()
    session.add(conv)
    await session.flush()
    await session.refresh(assistant_msg)

    from app.devices.companion import build_reaction_text, speak_to_user_devices
    await speak_to_user_devices(
        session,
        current_user.id,
        build_reaction_text("ai_reply", user_name=current_user.name, detail=reply),
    )

    return TutorResponse(
        conversation_id=conv_id,
        content=reply,
        created_at=assistant_msg.created_at,
    )


@router.get("/tutor/conversations", response_model=ConversationListResponse)
async def list_conversations(
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    count_q = select(func.count(AIConversation.id)).where(AIConversation.user_id == current_user.id)
    total = (await session.execute(count_q)).scalar()

    convs = (await session.execute(
        select(AIConversation)
        .where(AIConversation.user_id == current_user.id)
        .order_by(AIConversation.updated_at.desc())
    )).scalars().all()

    items = []
    for c in convs:
        msg_count = (await session.execute(
            select(func.count(AIMessage.id)).where(AIMessage.conversation_id == c.id)
        )).scalar()
        items.append(ConversationListItem(
            id=c.id,
            title=c.title,
            education_level=c.education_level,
            subject=c.subject,
            message_count=msg_count,
            created_at=c.created_at,
            updated_at=c.updated_at,
        ))

    return ConversationListResponse(total=total, items=items)


@router.get("/tutor/conversations/{conv_id}", response_model=ConversationDetail)
async def get_conversation(
    conv_id: int,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    conv = (await session.execute(
        select(AIConversation).where(
            AIConversation.id == conv_id,
            AIConversation.user_id == current_user.id,
        )
    )).scalar_one_or_none()

    if not conv:
        raise HTTPException(status_code=404, detail="Conversation not found")

    messages = (await session.execute(
        select(AIMessage)
        .where(AIMessage.conversation_id == conv_id)
        .order_by(AIMessage.created_at.asc())
    )).scalars().all()

    return ConversationDetail(
        id=conv.id,
        title=conv.title,
        education_level=conv.education_level,
        subject=conv.subject,
        messages=[{"role": m.role, "content": m.content, "created_at": m.created_at} for m in messages],
        created_at=conv.created_at,
        updated_at=conv.updated_at,
    )


# ——— YouTube video search ———

YOUTUBE_QUERY_PROMPT = (
    "Buat satu kueri pencarian YouTube singkat (maksimal 7 kata) dalam bahasa Indonesia "
    "untuk video edukasi tentang topik: {topic} untuk jenjang {level}. "
    "Balas HANYA kuerinya, tanpa kutip, tanpa kata lain."
)


@router.get("/youtube/search")
async def search_youtube_videos(
    q: str = Query(..., min_length=2, max_length=200),
    level: str = Query(default="SD", max_length=20),
    current_user: User = Depends(get_current_user_dependency),
):
    """Cari video YouTube sesuai topik (bahasa Indonesia). Memakai AI untuk menyusun query bila tersedia."""
    try:
        query = await _refine_query(q, level)
    except Exception:
        query = q
    try:
        videos = await provider_search_youtube(query, limit=3)
        return {"query": query, "items": videos}
    except Exception as e:
        raise HTTPException(status_code=502, detail=f"YouTube search error: {str(e)}")


async def _refine_query(q: str, level: str) -> str:
    if not settings.AI_API_KEY:
        return q
    try:
        reply = await chat(
            [{"role": "user", "content": YOUTUBE_QUERY_PROMPT.format(topic=q, level=level)}],
            education_level=level,
            max_tokens=50,
            temperature=0.2,
        )
        refined = reply.strip().strip('"').strip("'").strip()
        if refined and len(refined) <= 120:
            return refined
    except Exception:
        pass
    return q


# ——— STT (Speech-to-Text) ———


@router.post("/stt", response_model=STTResponse)
async def speech_to_text(
    file: UploadFile = File(...),
    language: str = Query(default="id"),
    current_user: User = Depends(get_current_user_dependency),
):
    if not settings.AI_API_KEY:
        raise HTTPException(status_code=501, detail="AI provider not configured (AI_API_KEY missing)")

    allowed_types = ["audio/wav", "audio/mp3", "audio/mpeg", "audio/webm", "audio/ogg"]
    if file.content_type not in allowed_types:
        raise HTTPException(status_code=400, detail=f"Unsupported audio format: {file.content_type}")

    # Save temp
    suffix = Path(file.filename).suffix if file.filename else ".wav"
    with tempfile.NamedTemporaryFile(delete=False, suffix=suffix) as tmp:
        content = await file.read()
        tmp.write(content)
        tmp_path = tmp.name

    try:
        text = await provider_transcribe(tmp_path, language=language)
    finally:
        os.unlink(tmp_path)

    return STTResponse(text=text)


# ——— TTS (Text-to-Speech) ———


@router.post("/tts")
async def text_to_speech(
    data: TTSRequest,
    current_user: User = Depends(get_current_user_dependency),
):
    if not settings.AI_API_KEY:
        raise HTTPException(status_code=501, detail="AI provider not configured (AI_API_KEY missing)")

    try:
        audio_bytes = await provider_tts(data.text, voice=data.voice)
    except Exception as e:
        raise HTTPException(status_code=502, detail=f"TTS service error: {str(e)}")

    media_type = "audio/wav" if audio_bytes.startswith(b"RIFF") else "audio/mpeg"
    filename = "speech.wav" if media_type == "audio/wav" else "speech.mp3"

    return Response(
        content=audio_bytes,
        media_type=media_type,
        headers={"Content-Disposition": f"inline; filename={filename}"},
    )


@router.get("/voices")
async def list_available_voices():
    """List available TTS voice options across ElevenLabs, Gemini, and Edge."""
    return {"voices": get_available_voices()}



# ——— Vision (Multimodal Image Analysis) ———


@router.post("/vision", response_model=VisionResponse)
async def analyze_image(
    data: VisionRequest,
    session: AsyncSession = Depends(get_session),
    current_user: User = Depends(get_current_user_dependency),
):
    if not settings.AI_API_KEY:
        raise HTTPException(status_code=501, detail="AI provider not configured (AI_API_KEY missing)")

    clean_b64 = data.image
    if "," in clean_b64:
        clean_b64 = clean_b64.split(",", 1)[1]

    try:
        reply = await vision_chat(
            prompt=data.prompt or "Jelaskan gambar ini untuk saya.",
            image_base64=clean_b64,
            education_level=data.education_level or "SD",
            subject=data.subject or "informatika",
        )
        from app.devices.companion import build_reaction_text, speak_to_user_devices
        await speak_to_user_devices(
            session,
            current_user.id,
            build_reaction_text("ai_reply", user_name=current_user.name, detail=reply),
        )
        return VisionResponse(reply=reply)
    except Exception as e:
        raise HTTPException(status_code=502, detail=f"Vision service error: {str(e)}")

