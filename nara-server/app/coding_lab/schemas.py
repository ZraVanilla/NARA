"""Coding Lab request/response schemas."""
from datetime import datetime
from pydantic import BaseModel, Field


class ExerciseCreate(BaseModel):
    subject: str
    education_level: str
    title: str
    description: str
    language: str = "python"
    starter_code: str = ""
    test_cases: str = "[]"
    expected_output: str = ""
    points: int = 10
    order: int = 0


class ExerciseOut(BaseModel):
    id: int
    subject: str
    education_level: str
    title: str
    description: str
    language: str
    starter_code: str
    test_cases: str
    points: int
    order: int

    class Config:
        from_attributes = True


class ExerciseListItem(BaseModel):
    id: int
    subject: str
    education_level: str
    title: str
    language: str
    points: int
    description: str = ""
    starter_code: str = ""
    test_cases: str = "[]"

    class Config:
        from_attributes = True


class ExerciseListResponse(BaseModel):
    total: int
    items: list[ExerciseListItem]


class CodeSubmit(BaseModel):
    code: str


class SubmissionOut(BaseModel):
    id: int
    exercise_id: int
    language: str
    result: str
    output: str
    error_message: str
    passed_count: int
    total_count: int
    execution_time_ms: int
    points_earned: int
    submitted_at: datetime

    class Config:
        from_attributes = True


class SubmissionListItem(BaseModel):
    id: int
    exercise_id: int
    result: str
    passed_count: int
    total_count: int
    points_earned: int
    submitted_at: datetime

    class Config:
        from_attributes = True


class SubmissionListResponse(BaseModel):
    total: int
    items: list[SubmissionListItem]
