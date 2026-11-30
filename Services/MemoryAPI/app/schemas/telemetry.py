from __future__ import annotations

from typing import Literal

from pydantic import BaseModel, ConfigDict, Field

TelemetryEventType = Literal[
    "NarrativeChoice",
    "MemoryMutation",
    "ClockInstability",
    "EndingReached",
    "CrashBreadcrumb",
]

TelemetryScalar = str | int | float | bool


class TelemetryEventIn(BaseModel):
    """Single typed gameplay event emitted by UEdrathTelemetrySubsystem."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    event_type: TelemetryEventType
    event_name: str = Field(min_length=1, max_length=64)
    payload: dict[str, TelemetryScalar] = Field(default_factory=dict)
    timestamp_seconds: float = Field(default=0.0, ge=0.0, le=1_000_000.0)


class TelemetryBatchIngestRequest(BaseModel):
    """Bounded batch of telemetry events per gameplay session."""

    model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)

    session_id: str = Field(min_length=2, max_length=64, pattern=r"^[A-Za-z0-9_.-]+$")
    chapter: int = Field(default=1, ge=1, le=1000)
    events: list[TelemetryEventIn] = Field(min_length=1, max_length=256)


class TelemetryBatchIngestResponse(BaseModel):
    """Confirmation payload returning count of durably persisted telemetry events."""

    model_config = ConfigDict(strict=True)

    player_id: str
    session_id: str
    ingested_count: int


class InstabilityHotspotItem(BaseModel):
    """Per-region Black Clock temporal instability aggregation."""

    model_config = ConfigDict(strict=True)

    region: int
    event_count: int
    total_instability: float
    avg_amount: float


class TelemetrySummaryResponse(BaseModel):
    """Playtest analytics summary scoped strictly to player_id."""

    model_config = ConfigDict(strict=True)

    player_id: str
    total_events: int
    distinct_sessions: int
    counts_by_type: dict[str, int]
    endings_distribution: dict[str, int]
    instability_hotspots: list[InstabilityHotspotItem]
