"""Add server-side expiry to device pairing challenges.

Revision ID: 20260921_01
Revises:
Create Date: 2026-09-21
"""

from typing import Sequence, Union

from alembic import op
import sqlalchemy as sa


revision: str = "20260921_01"
down_revision: Union[str, None] = "20260921_00"
branch_labels: Union[str, Sequence[str], None] = None
depends_on: Union[str, Sequence[str], None] = None


def upgrade() -> None:
    bind = op.get_bind()
    inspector = sa.inspect(bind)
    if "device_pairings" not in inspector.get_table_names():
        return
    if "expires_at" in {column["name"] for column in inspector.get_columns("device_pairings")}:
        return
    op.add_column(
        "device_pairings",
        sa.Column("expires_at", sa.DateTime(timezone=True), nullable=True),
    )


def downgrade() -> None:
    bind = op.get_bind()
    inspector = sa.inspect(bind)
    if "device_pairings" not in inspector.get_table_names():
        return
    if "expires_at" not in {column["name"] for column in inspector.get_columns("device_pairings")}:
        return
    op.drop_column("device_pairings", "expires_at")
