from pydantic import BaseModel, Field
from typing import Optional
from datetime import datetime


class QuestionItem(BaseModel):
    id: int
    material_id: int
    question_type: str
    difficulty: str
    question_text: str
    options: Optional[dict] = None
    points: int
    order: int

    model_config = {"from_attributes": True}


class QuestionWithAnswer(QuestionItem):
    correct_answer: str
    explanation: Optional[str] = None


class AnswerSubmission(BaseModel):
    question_id: int
    answer: str


class AnswerCheck(BaseModel):
    answer: str


class AnswerCheckResult(BaseModel):
    is_correct: bool
    correct_answer: str
    explanation: Optional[str] = None
    points_earned: int
    tts_url: Optional[str] = None


class SessionStart(BaseModel):
    material_id: Optional[int] = None
    education_level: Optional[str] = None
    subject: Optional[str] = None
    question_count: int = Field(default=10, ge=1, le=50)
    difficulty: Optional[str] = None


class SessionResult(BaseModel):
    session_id: int
    material_id: Optional[int] = None
    total_questions: int
    correct_count: int
    total_score: int
    max_score: int
    percentage: float
    completed: bool
    answers: list[dict]  # [{question_id, user_answer, is_correct, points_earned, correct_answer, explanation}]
    created_at: datetime
    completed_at: Optional[datetime]


class SessionListItem(BaseModel):
    id: int
    material_id: Optional[int]
    education_level: Optional[str]
    subject: Optional[str]
    total_questions: int
    correct_count: int
    percentage: float
    completed: bool
    created_at: datetime
    completed_at: Optional[datetime]

    model_config = {"from_attributes": True}


class SessionListResponse(BaseModel):
    total: int
    items: list[SessionListItem]
