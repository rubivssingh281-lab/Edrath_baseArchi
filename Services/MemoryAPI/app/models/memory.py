from __future__ import annotations

from datetime import UTC, datetime

from sqlalchemy import DateTime, Float, Index, Integer, String, Text, UniqueConstraint
from sqlalchemy.orm import Mapped, mapped_column

from app.core.database import Base


def _utcnow() -> datetime:
    return datetime.now(UTC)


class CharacterMemoryState(Base):
    """Per-character persistent relationship state and rolling story summary scoped to player_id."""

    __tablename__ = "character_memory_states"
    __table_args__ = (
        UniqueConstraint("player_id", "character_id", name="uq_player_character_state"),
        Index("ix_char_state_player_char", "player_id", "character_id"),
    )

    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=True)
    player_id: Mapped[str] = mapped_column(String(64), nullable=False)
    character_id: Mapped[str] = mapped_column(String(64), nullable=False)
    loyalty: Mapped[float] = mapped_column(Float, nullable=False, default=50.0)
    suspicion: Mapped[float] = mapped_column(Float, nullable=False, default=10.0)
    emotional_stance: Mapped[str] = mapped_column(String(48), nullable=False, default="Neutral")
    rolling_summary: Mapped[str] = mapped_column(Text, nullable=False, default="")
    updated_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), nullable=False, default=_utcnow
    )


class DialogueTurnRecord(Base):
    """Chronological conversation log enabling full episodic history restoration across sessions."""

    __tablename__ = "dialogue_turns"
    __table_args__ = (
        UniqueConstraint("player_id", "idempotency_key", name="uq_turn_player_idempotency"),
        Index("ix_turns_player_char_id", "player_id", "character_id", "id"),
    )

    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=True)
    player_id: Mapped[str] = mapped_column(String(64), nullable=False)
    character_id: Mapped[str] = mapped_column(String(64), nullable=False)
    speaker: Mapped[str] = mapped_column(String(64), nullable=False)
    utterance: Mapped[str] = mapped_column(Text, nullable=False)
    loyalty_delta: Mapped[float] = mapped_column(Float, nullable=False, default=0.0)
    suspicion_delta: Mapped[float] = mapped_column(Float, nullable=False, default=0.0)
    idempotency_key: Mapped[str | None] = mapped_column(String(128), nullable=True)
    created_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), nullable=False, default=_utcnow
    )


class WorldFactRecord(Base):
    """Established canon world state synced with Edrath timeline mutation versions."""

    __tablename__ = "world_facts"
    __table_args__ = (
        UniqueConstraint("player_id", "fact_tag", name="uq_player_world_fact"),
        Index("ix_world_fact_player", "player_id"),
    )

    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=True)
    player_id: Mapped[str] = mapped_column(String(64), nullable=False)
    fact_tag: Mapped[str] = mapped_column(String(128), nullable=False)
    statement: Mapped[str] = mapped_column(Text, nullable=False)
    mutation_version: Mapped[int] = mapped_column(Integer, nullable=False, default=1)
    region: Mapped[str] = mapped_column(String(64), nullable=False, default="Veyl")
    updated_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), nullable=False, default=_utcnow
    )


class PlayerDetailRecord(Base):
    """Explicit personal details or promises shared by the user/player across sessions."""

    __tablename__ = "player_details"
    __table_args__ = (
        UniqueConstraint("player_id", "detail_key", name="uq_player_detail_key"),
        Index("ix_player_detail_player", "player_id"),
    )

    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=True)
    player_id: Mapped[str] = mapped_column(String(64), nullable=False)
    detail_key: Mapped[str] = mapped_column(String(96), nullable=False)
    detail_value: Mapped[str] = mapped_column(Text, nullable=False)
    category: Mapped[str] = mapped_column(String(48), nullable=False, default="PlayerProfile")
    updated_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), nullable=False, default=_utcnow
    )


class TemporalMemoryEdge(Base):
    """Bi-temporal knowledge graph edge tracking both story valid-time and ingestion time."""

    __tablename__ = "temporal_memory_edges"
    __table_args__ = (
        Index(
            "ix_temporal_edge_lookup",
            "player_id",
            "subject",
            "predicate",
            "timeline_state",
        ),
        Index(
            "ix_temporal_edge_window",
            "player_id",
            "valid_from_chapter",
            "valid_to_chapter",
        ),
    )

    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=True)
    player_id: Mapped[str] = mapped_column(String(64), nullable=False)
    subject: Mapped[str] = mapped_column(String(96), nullable=False)
    predicate: Mapped[str] = mapped_column(String(96), nullable=False)
    object_value: Mapped[str] = mapped_column(String(256), nullable=False)
    fact_summary: Mapped[str] = mapped_column(Text, nullable=False)
    timeline_state: Mapped[str] = mapped_column(
        String(48), nullable=False, default="PresentTimeline"
    )
    valid_from_chapter: Mapped[int] = mapped_column(Integer, nullable=False, default=1)
    valid_to_chapter: Mapped[int | None] = mapped_column(Integer, nullable=True, default=None)
    valid_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), nullable=False, default=_utcnow
    )
    invalidated_at: Mapped[datetime | None] = mapped_column(
        DateTime(timezone=True), nullable=True, default=None
    )
    tx_recorded_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), nullable=False, default=_utcnow
    )
    confidence: Mapped[float] = mapped_column(Float, nullable=False, default=1.0)
    embedding_json: Mapped[str] = mapped_column(Text, nullable=False, default="")


class PlayerSlotEpoch(Base):
    """Monotonic save-slot wipe counter fencing stale background extractors against wipes."""

    __tablename__ = "player_slot_epochs"

    player_id: Mapped[str] = mapped_column(String(64), primary_key=True)
    wipe_epoch: Mapped[int] = mapped_column(Integer, nullable=False, default=0)
    updated_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), nullable=False, default=_utcnow
    )
