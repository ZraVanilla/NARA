from datetime import datetime
from pydantic import BaseModel, Field


class TokenCreateRequest(BaseModel):
    name: str = Field(default="VS Code", min_length=1, max_length=100)
    expires_in_days: int | None = Field(default=90, ge=1, le=3650)


class TokenItem(BaseModel):
    id: int
    name: str
    expires_at: datetime | None
    last_used_at: datetime | None
    created_at: datetime

    model_config = {"from_attributes": True}


class TokenCreateResponse(TokenItem):
    token: str
