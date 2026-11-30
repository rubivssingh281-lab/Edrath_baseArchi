from __future__ import annotations

import json
from collections import defaultdict
from typing import Annotated

from fastapi import APIRouter, Depends, status
from sqlalchemy import func, select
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
    """Aggregates narrative choices, endings & instability hotspots via SQL push-down."""
    # Push-down event type counts and distinct session counts cleanly inside SQL
    counts_stmt = (
        select(TelemetryEventRecord.event_type, func.count(TelemetryEventRecord.id))
        .where(TelemetryEventRecord.player_id == player_id)
        .group_by(TelemetryEventRecord.event_type)
    )
    count_rows = (await db.execute(counts_stmt)).all()
    counts_by_type = {str(ev_type): int(cnt) for ev_type, cnt in count_rows}
    total_events = sum(counts_by_type.values())

    sessions_stmt = select(
        func.count(func.distinct(TelemetryEventRecord.session_id))
    ).where(TelemetryEventRecord.player_id == player_id)
    distinct_sessions = int((await db.scalar(sessions_stmt)) or 0)

    # Stream only EndingReached & ClockInstability rows for detailed payload breakdown
    detail_stmt = (
        select(TelemetryEventRecord.event_type, TelemetryEventRecord.payload_json)
        .where(
            TelemetryEventRecord.player_id == player_id,
            TelemetryEventRecord.event_type.in_(("EndingReached", "ClockInstability")),
        )
    )
    detail_rows = (await db.execute(detail_stmt)).all()

    endings: dict[str, int] = defaultdict(int)
    region_totals: dict[int, float] = defaultdict(float)
    region_counts: dict[int, int] = defaultdict(int)

    for ev_type, payload_raw in detail_rows:
        try:
            data = json.loads(payload_raw)
        except (ValueError, TypeError):
            continue
        if not isinstance(data, dict):
            continue

        if ev_type == "EndingReached" and "ending" in data:
            endings[str(data["ending"])] += 1
        elif ev_type == "ClockInstability" and "region" in data and "amount" in data:
            region_id = int(data["region"])
            region_totals[region_id] += float(data["amount"])
            region_counts[region_id] += 1

    hotspots = [
        InstabilityHotspotItem(
            region=region_id,
            event_count=region_counts[region_id],
            total_instability=round(total_val, 2),
            avg_amount=round(total_val / region_counts[region_id], 2),
        )
        for region_id, total_val in region_totals.items()
    ]
    hotspots.sort(key=lambda item: item.total_instability, reverse=True)

    return TelemetrySummaryResponse(
        player_id=player_id,
        total_events=total_events,
        distinct_sessions=distinct_sessions,
        counts_by_type=counts_by_type,
        endings_distribution=dict(endings),
        instability_hotspots=hotspots,
    )
