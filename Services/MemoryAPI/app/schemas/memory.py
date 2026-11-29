from __future__ import annotations

from datetime import datetime

from pydantic import BaseModel, ConfigDict, Field


class ProblemDetail(BaseModel):
    """Standardized RFC 9457 Problem Details error payload."""

    model_config = ConfigDict(extra="forbid", strict=True)

    type: str = "about:blank"
    title: str
    status: int
    detail: str
    instance: str | None = None


class DialogueTurnCreateRequest(BaseModel):
    """Incoming dialogue turn logged from Unreal Engine or a roleplay client."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    character_id: str = Field(min_length=2, max_length=64, pattern=r"^[A-Za-z0-9_.-]+$")
    speaker: str = Field(min_length=1, max_length=64)
    utterance: str = Field(min_length=1, max_length=4000)
    loyalty_delta: float = Field(default=0.0, ge=-100.0, le=100.0)
    suspicion_delta: float = Field(default=0.0, ge=-100.0, le=100.0)
    emotional_stance: str | None = Field(default=None, min_length=1, max_length=48)


class DialogueTurnResponse(BaseModel):
    """Serialized conversation turn record."""

    model_config = ConfigDict(from_attributes=True, strict=True)

    id: int
    character_id: str
    speaker: str
    utterance: str
    loyalty_delta: float
    suspicion_delta: float
    created_at: datetime


class WorldFactUpsertRequest(BaseModel):
    """Established canon world fact with monotonic timeline mutation versioning."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    fact_tag: str = Field(min_length=2, max_length=128, pattern=r"^[A-Za-z0-9_.-]+$")
    statement: str = Field(min_length=1, max_length=2000)
    mutation_version: int = Field(default=1, ge=1, le=100000)
    region: str = Field(default="Veyl", min_length=1, max_length=64)


class WorldFactResponse(BaseModel):
    """Serialized established world fact."""

    model_config = ConfigDict(from_attributes=True, strict=True)

    fact_tag: str
    statement: str
    mutation_version: int
    region: str
    updated_at: datetime


class PlayerDetailUpsertRequest(BaseModel):
    """User/player personal fact or choice detail preserved between sessions."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    detail_key: str = Field(min_length=1, max_length=96, pattern=r"^[A-Za-z0-9_.-]+$")
    detail_value: str = Field(min_length=1, max_length=2000)
    category: str = Field(default="PlayerProfile", min_length=1, max_length=48)


class PlayerDetailResponse(BaseModel):
    """Serialized player profile detail."""

    model_config = ConfigDict(from_attributes=True, strict=True)

    detail_key: str
    detail_value: str
    category: str
    updated_at: datetime


class CharacterMemoryStateResponse(BaseModel):
    """Serialized per-character relationship state & compacted rolling summary."""

    model_config = ConfigDict(from_attributes=True, strict=True)

    character_id: str
    loyalty: float
    suspicion: float
    emotional_stance: str
    rolling_summary: str
    updated_at: datetime


class CharacterContextResponse(BaseModel):
    """Complete cross-session prompt & gameplay memory restoration bundle for a character."""

    model_config = ConfigDict(strict=True)

    player_id: str
    character_id: str
    character_state: CharacterMemoryStateResponse
    recent_turns: list[DialogueTurnResponse]
    world_facts: list[WorldFactResponse]
    player_details: list[PlayerDetailResponse]


class MemoryResetResponse(BaseModel):
    """Confirmation payload after clearing a character's episodic session history."""

    model_config = ConfigDict(strict=True)

    player_id: str
    character_id: str
    deleted_turns: int
