"""Create the initial NARA schema for a clean database."""
from typing import Sequence, Union
from alembic import op

from app.core.database import Base
from app.auth.models import User, PersonalAccessToken  # noqa: F401
from app.education.models import Material, UserProgress  # noqa: F401
from app.practice.models import Question, PracticeSession, PracticeAnswer  # noqa: F401
from app.devices.models import Device, DevicePairing, DeviceCommand  # noqa: F401
from app.ai.models import AIConversation, AIMessage  # noqa: F401
from app.coding_lab.models import CodingLabExercise, CodingLabSubmission  # noqa: F401

revision: str = "20260921_00"
down_revision: Union[str, None] = None
branch_labels: Union[str, Sequence[str], None] = None
depends_on: Union[str, Sequence[str], None] = None


def upgrade() -> None:
    Base.metadata.create_all(bind=op.get_bind())


def downgrade() -> None:
    Base.metadata.drop_all(bind=op.get_bind())
