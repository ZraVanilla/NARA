"""Store the questions selected for each practice session."""
from typing import Sequence, Union
from alembic import op
import sqlalchemy as sa

revision: str = "20260921_03"
down_revision: Union[str, None] = "20260921_02"
branch_labels: Union[str, Sequence[str], None] = None
depends_on: Union[str, Sequence[str], None] = None


def upgrade() -> None:
    bind = op.get_bind()
    inspector = sa.inspect(bind)
    if "practice_sessions" not in inspector.get_table_names():
        return
    if "question_ids" in {column["name"] for column in inspector.get_columns("practice_sessions")}:
        return
    op.add_column("practice_sessions", sa.Column("question_ids", sa.JSON(), nullable=True))


def downgrade() -> None:
    op.drop_column("practice_sessions", "question_ids")
