from datetime import datetime
from pydantic import BaseModel, Field
from typing import Optional


class TutorMessage(BaseModel):
    content: str = Field(..., min_length=1, max_length=4000)


class TutorConversationStart(BaseModel):
    education_level: str = Field(default="SD")
    subject: str = Field(default="informatika")
    title: Optional[str] = None


class TutorResponse(BaseModel):
    conversation_id: int
    role: str = "assistant"
    content: str
    tokens: Optional[int] = None
    created_at: datetime


class ConversationListItem(BaseModel):
    id: int
    title: str
    education_level: Optional[str] = None
    subject: Optional[str] = None
    message_count: int = 0
    created_at: datetime
    updated_at: datetime


class ConversationListResponse(BaseModel):
    total: int
    items: list[ConversationListItem]


class ConversationDetail(BaseModel):
    id: int
    title: str
    education_level: Optional[str] = None
    subject: Optional[str] = None
    messages: list[dict]
    created_at: datetime
    updated_at: datetime


class STTResponse(BaseModel):
    text: str


class TTSRequest(BaseModel):
    text: str = Field(..., min_length=1, max_length=4096)
    voice: str = Field(default="kore")



class VisionRequest(BaseModel):
    prompt: Optional[str] = "Jelaskan gambar ini untuk saya."
    image: str = Field(..., description="Base64 encoded JPEG or PNG image")
    education_level: Optional[str] = "SD"
    subject: Optional[str] = "informatika"


class VisionResponse(BaseModel):
    reply: str

