"""Coding Lab: sandboxed code exercises (CODING_LAB mode)."""

from datetime import datetime, timezone
from sqlalchemy import Column, Integer, String, Text, ForeignKey, DateTime, Boolean, Enum as SAEnum
import enum

from app.core.database import Base


class CodeLanguage(str, enum.Enum):
    PYTHON = "python"
    JAVASCRIPT = "javascript"


class LabResult(str, enum.Enum):
    PENDING = "pending"
    PASSED = "passed"
    FAILED = "failed"
    TIMEOUT = "timeout"
    ERROR = "error"


class CodingLabExercise(Base):
    __tablename__ = "coding_lab_exercises"

    id = Column(Integer, primary_key=True)
    subject = Column(String(30), nullable=False)
    education_level = Column(String(10), nullable=False)
    title = Column(String(200), nullable=False)
    description = Column(Text, nullable=False)
    language = Column(SAEnum(CodeLanguage), default=CodeLanguage.PYTHON, nullable=False)
    starter_code = Column(Text, default="")
    test_cases = Column(Text, default="[]")  # JSON: [{"input":"a=1,b=2","expected_output":"3"}]
    expected_output = Column(Text, default="")
    points = Column(Integer, default=10)
    order = Column(Integer, default=0)
    is_active = Column(Boolean, default=True)
    created_at = Column(DateTime, default=lambda: datetime.now(timezone.utc).replace(tzinfo=None))

    def __repr__(self):
        return f"<CodingLabExercise {self.title}>"


class CodingLabSubmission(Base):
    __tablename__ = "coding_lab_submissions"

    id = Column(Integer, primary_key=True)
    user_id = Column(Integer, ForeignKey("users.id"), nullable=False)
    exercise_id = Column(Integer, ForeignKey("coding_lab_exercises.id"), nullable=False)
    code = Column(Text, nullable=False)
    language = Column(SAEnum(CodeLanguage), nullable=False)
    result = Column(SAEnum(LabResult), default=LabResult.PENDING, nullable=False)
    output = Column(Text, default="")  # stdout/stderr
    error_message = Column(Text, default="")
    passed_count = Column(Integer, default=0)
    total_count = Column(Integer, default=0)
    execution_time_ms = Column(Integer, default=0)
    points_earned = Column(Integer, default=0)
    submitted_at = Column(DateTime, default=lambda: datetime.now(timezone.utc).replace(tzinfo=None))

    def __repr__(self):
        return f"<CodingLabSubmission user={self.user_id} exercise={self.exercise_id}>"
