from __future__ import annotations

from collections import defaultdict
import json
from typing import Annotated

from fastapi import APIRouter, Depends, status
from sqlalchemy import select
from sqlalchemy.ext.asyncio import AsyncSession

from app.core.database import get_db
from app.core.security import get_verified_player_id
from app.models.telemetry import TelemetryEventRecord
from app.schemas.telemetry import (
    InstabilityHotspotItem,
    TelemetryBatchIngestRequest,
    TelemetryBatchIngestResponse,
    TelemetrySummaryResponse,
)

router = APIRouter(prefix="/telemetry", tags=["Telemetry"])

VerifiedPlayerId = Annotated[str, Depends(get_verified_player_id)]
DbSession = Annotated[AsyncSession, Depends(get_db)]


@router.post(
    "/{player_id}/batches",
    response_model=TelemetryBatchIngestResponse,
    status_code=status.HTTP_201_CREATED,
)
async def ingest_telemetry_batch(
    player_id: VerifiedPlayerId,
    payload: TelemetryBatchIngestRequest,
    db: DbSession,
) -> TelemetryBatchIngestResponse:
    """Ingests a bounded batch of playtest telemetry events scoped to player_id."""
    records = [
        TelemetryEventRecord(
            player_id=player_id,
            session_id=payload.session_id,
            chapter=payload.chapter,
            event_type=item.event_type,
            event_name=item.event_name,
            payload_json=json.dumps(item.payload, separators=(",", ":")),
            timestamp_seconds=float(item.timestamp_seconds),
        )
        for item in payload.events
    ]
    db.add_all(records)
    await db.flush()
    return TelemetryBatchIngestResponse(
        player_id=player_id,
        session_id=payload.session_id,
        ingested_count=len(records),
    )


@router.get(
    "/{player_id}/summary",
    response_model=TelemetrySummaryResponse,
    status_code=status.HTTP_200_OK,
)
async def fetch_telemetry_summary(
    player_id: VerifiedPlayerId,
    db: DbSession,
) -> TelemetrySummaryResponse:
    """Aggregates narrative choices, ending distributions, and instability hotspots."""
    stmt = (
        select(TelemetryEventRecord)
        .where(TelemetryEventRecord.player_id == player_id)
        .order_by(TelemetryEventRecord.id.asc())
    )
    rows = list((await db.scalars(stmt)).all())

    sessions: set[str] = set()
    counts_by_type: dict[str, int] = defaultdict(int)
    endings: dict[str, int] = defaultdict(int)
    region_totals: dict[int, list[float]] = defaultdict(list)

    for row in rows:
        sessions.add(row.session_id)
        counts_by_type[row.event_type] += 1
        try:
            data = json.loads(row.payload_json)
        except (ValueError, TypeError):
            data = {}
        if not isinstance(data, dict):
            continue

        if row.event_type == "EndingReached" and "ending" in data:
            endings[str(data["ending"])] += 1
        elif row.event_type == "ClockInstability" and "region" in data and "amount" in data:
            region_id = int(data["region"])
            amount = float(data["amount"])
            region_totals[region_id].append(amount)

    hotspots = [
        InstabilityHotspotItem(
            region=region_id,
            event_count=len(amounts),
            total_instability=round(sum(amounts), 2),
            avg_amount=round(sum(amounts) / len(amounts), 2),
        )
        for region_id, amounts in region_totals.items()
    ]
    hotspots.sort(key=lambda item: item.total_instability, reverse=True)

    return TelemetrySummaryResponse(
        player_id=player_id,
        total_events=len(rows),
        distinct_sessions=len(sessions),
        counts_by_type=dict(counts_by_type),
        endings_distribution=dict(endings),
        instability_hotspots=hotspots,
    )
