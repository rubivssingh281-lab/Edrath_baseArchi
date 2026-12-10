from __future__ import annotations

from datetime import datetime
from typing import Literal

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
    chapter: int = Field(default=1, ge=1, le=1000)
    timeline_state: str = Field(default="PresentTimeline", min_length=2, max_length=48)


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


class TemporalGraphEdgeUpsertRequest(BaseModel):
    """Bi-temporal world/relationship edge supporting non-destructive state evolution."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    subject: str = Field(min_length=2, max_length=96, pattern=r"^[A-Za-z0-9_.:-]+$")
    predicate: str = Field(min_length=2, max_length=96, pattern=r"^[A-Za-z0-9_.:-]+$")
    object_value: str = Field(min_length=1, max_length=256)
    fact_summary: str = Field(min_length=1, max_length=2000)
    chapter: int = Field(default=1, ge=1, le=1000)
    timeline_state: str = Field(default="PresentTimeline", min_length=2, max_length=48)
    confidence: float = Field(default=1.0, ge=0.0, le=1.0)


class TemporalGraphEdgeResponse(BaseModel):
    """Serialized bi-temporal knowledge graph edge with validity interval & ingestion timestamps."""

    model_config = ConfigDict(from_attributes=True, strict=True)

    id: int
    subject: str
    predicate: str
    object_value: str
    fact_summary: str
    timeline_state: str
    valid_from_chapter: int
    valid_to_chapter: int | None
    valid_at: datetime
    invalidated_at: datetime | None
    tx_recorded_at: datetime
    confidence: float


class TemporalGraphEdgeUpsertResponse(BaseModel):
    """Result of inserting or evolving a bi-temporal knowledge graph edge."""

    model_config = ConfigDict(strict=True)

    active_edge: TemporalGraphEdgeResponse
    invalidated_edge_id: int | None
    superseded_previous_fact: bool


class HybridMemoryHitResponse(BaseModel):
    """Ranked memory hit returned by hybrid BM25 + dense vector Reciprocal Rank Fusion."""

    model_config = ConfigDict(strict=True)

    source_type: str
    identifier: str
    content: str
    rrf_score: float
    vector_score: float
    lexical_score: float
    chapter: int | None = None
    timeline_state: str | None = None
    is_active: bool = True


class HybridMemoryQueryResponse(BaseModel):
    """Point-in-time bi-temporal + hybrid RRF recall response bundle."""

    model_config = ConfigDict(strict=True)

    player_id: str
    query: str
    as_of_chapter: int | None
    timeline_state: str | None
    total_candidates_evaluated: int
    hits: list[HybridMemoryHitResponse]


class CharacterContextResponse(BaseModel):
    """Complete cross-session prompt & gameplay memory restoration bundle for a character."""

    model_config = ConfigDict(strict=True)

    player_id: str
    character_id: str
    character_state: CharacterMemoryStateResponse
    recent_turns: list[DialogueTurnResponse]
    world_facts: list[WorldFactResponse]
    player_details: list[PlayerDetailResponse]
    active_graph_edges: list[TemporalGraphEdgeResponse] = Field(default_factory=list)


class CompanionSnapshotItem(BaseModel):
    """Compact companion state bundled inside an atomic save-state snapshot."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    character_id: str = Field(min_length=2, max_length=64, pattern=r"^[A-Za-z0-9_.-]+$")
    loyalty: float = Field(ge=0.0, le=100.0)
    suspicion: float = Field(ge=0.0, le=100.0)
    emotional_stance: str = Field(min_length=1, max_length=48)


class SaveSnapshotSyncRequest(BaseModel):
    """Atomic batch sync payload dispatched by UEdrathSaveSubsystem on autosave."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    chapter: int = Field(default=1, ge=1, le=1000)
    timeline_state: str = Field(default="PresentTimeline", min_length=2, max_length=48)
    settlement_day: int = Field(default=1, ge=1, le=7)
    loop_broken: bool = False
    pruned_futures_count: int = Field(default=0, ge=0, le=100000)
    companions: list[CompanionSnapshotItem] = Field(default_factory=list, max_length=32)
    world_facts: list[WorldFactUpsertRequest] = Field(default_factory=list, max_length=100)
    graph_edges: list[TemporalGraphEdgeUpsertRequest] = Field(default_factory=list, max_length=100)


class SaveSnapshotSyncResponse(BaseModel):
    """Confirmation summary after committing an atomic save snapshot."""

    model_config = ConfigDict(strict=True)

    player_id: str
    synced_companions: int
    synced_world_facts: int
    synced_graph_edges: int
    superseded_edges: int


class PlayerScopeTokenResponse(BaseModel):
    """Scoped HMAC-SHA256 capability token binding client requests strictly to player_id."""

    model_config = ConfigDict(strict=True)

    player_id: str
    player_token: str
    algorithm: str = "HMAC-SHA256"


class MemoryResetResponse(BaseModel):
    """Confirmation payload after clearing a character's episodic session history."""

    model_config = ConfigDict(strict=True)

    player_id: str
    character_id: str
    deleted_turns: int


class CampaignExportResponse(BaseModel):
    """Complete portable save-slot export across states, turns, facts, graph & telemetry."""

    model_config = ConfigDict(strict=True)

    player_id: str
    exported_at: datetime
    character_states: list[CharacterMemoryStateResponse] = Field(default_factory=list)
    dialogue_turns: list[DialogueTurnResponse] = Field(default_factory=list)
    world_facts: list[WorldFactResponse] = Field(default_factory=list)
    player_details: list[PlayerDetailResponse] = Field(default_factory=list)
    temporal_graph_edges: list[TemporalGraphEdgeResponse] = Field(default_factory=list)
    telemetry_events_count: int = 0


class PlayerWipeResponse(BaseModel):
    """Atomic confirmation counts after wiping an entire save slot's cloud memory & telemetry."""

    model_config = ConfigDict(strict=True)

    player_id: str
    deleted_character_states: int
    deleted_dialogue_turns: int
    deleted_world_facts: int
    deleted_player_details: int
    deleted_temporal_edges: int
    deleted_telemetry_events: int


class CampaignCharacterStateImportItem(BaseModel):
    """Portable character memory state payload for campaign restore."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    character_id: str = Field(min_length=2, max_length=64, pattern=r"^[A-Za-z0-9_.-]+$")
    loyalty: float = Field(default=50.0, ge=0.0, le=100.0)
    suspicion: float = Field(default=10.0, ge=0.0, le=100.0)
    emotional_stance: str = Field(default="Neutral", min_length=1, max_length=48)
    rolling_summary: str = Field(default="", max_length=4000)


class CampaignDialogueTurnImportItem(BaseModel):
    """Portable chronological dialogue turn payload for campaign restore."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    character_id: str = Field(min_length=2, max_length=64, pattern=r"^[A-Za-z0-9_.-]+$")
    speaker: str = Field(min_length=1, max_length=64)
    utterance: str = Field(min_length=1, max_length=4000)
    loyalty_delta: float = Field(default=0.0, ge=-100.0, le=100.0)
    suspicion_delta: float = Field(default=0.0, ge=-100.0, le=100.0)


class CampaignTemporalEdgeImportItem(BaseModel):
    """Portable bi-temporal knowledge graph edge payload for campaign restore."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    subject: str = Field(min_length=2, max_length=96, pattern=r"^[A-Za-z0-9_.:-]+$")
    predicate: str = Field(min_length=2, max_length=96, pattern=r"^[A-Za-z0-9_.:-]+$")
    object_value: str = Field(min_length=1, max_length=256)
    fact_summary: str = Field(min_length=1, max_length=2000)
    timeline_state: str = Field(default="PresentTimeline", min_length=2, max_length=48)
    valid_from_chapter: int = Field(default=1, ge=1, le=1000)
    valid_to_chapter: int | None = Field(default=None, ge=1, le=1000)
    confidence: float = Field(default=1.0, ge=0.0, le=1.0)


class CampaignImportRequest(BaseModel):
    """Transactional portable campaign import payload scoped to a single player_id."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    replace_existing: bool = True
    character_states: list[CampaignCharacterStateImportItem] = Field(
        default_factory=list, max_length=64
    )
    dialogue_turns: list[CampaignDialogueTurnImportItem] = Field(
        default_factory=list, max_length=2000
    )
    world_facts: list[WorldFactUpsertRequest] = Field(default_factory=list, max_length=500)
    player_details: list[PlayerDetailUpsertRequest] = Field(
        default_factory=list, max_length=500
    )
    temporal_graph_edges: list[CampaignTemporalEdgeImportItem] = Field(
        default_factory=list, max_length=500
    )


class CampaignImportResponse(BaseModel):
    """Confirmation summary after restoring a portable campaign bundle."""

    model_config = ConfigDict(strict=True)

    player_id: str
    replaced_existing: bool
    imported_character_states: int
    imported_dialogue_turns: int
    imported_world_facts: int
    imported_player_details: int
    imported_temporal_edges: int


class PlayerMemorySummaryResponse(BaseModel):
    """Lightweight SQL COUNT summary for save-slot inspection without loading text payloads."""

    model_config = ConfigDict(strict=True)

    player_id: str
    character_states_count: int
    dialogue_turns_count: int
    world_facts_count: int
    player_details_count: int
    active_graph_edges_count: int
    historical_graph_edges_count: int
    telemetry_events_count: int
    wipe_epoch: int


TimelineChangeKind = Literal["ADDED", "CHANGED", "REMOVED"]


class TimelineDiffItem(BaseModel):
    """Single bi-temporal state delta between two campaign chapters."""

    model_config = ConfigDict(strict=True)

    subject: str
    predicate: str
    timeline_state: str
    change_type: TimelineChangeKind
    before_object: str | None = None
    after_object: str | None = None
    before_summary: str | None = None
    after_summary: str | None = None


class TimelineDiffResponse(BaseModel):
    """Structured narrative evolution audit between from_chapter and to_chapter."""

    model_config = ConfigDict(strict=True)

    player_id: str
    from_chapter: int
    to_chapter: int
    total_changes: int
    added_count: int
    changed_count: int
    removed_count: int
    items: list[TimelineDiffItem] = Field(default_factory=list)


class DialogueTurnListResponse(BaseModel):
    """Offset-paginated chronological dialogue history response."""

    model_config = ConfigDict(strict=True)

    player_id: str
    character_id: str | None
    total_count: int
    offset: int
    limit: int
    items: list[DialogueTurnResponse] = Field(default_factory=list)
