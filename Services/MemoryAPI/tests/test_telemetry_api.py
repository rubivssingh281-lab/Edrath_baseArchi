from __future__ import annotations

from collections.abc import AsyncGenerator
from pathlib import Path

import pytest
from httpx import ASGITransport, AsyncClient
from sqlalchemy.ext.asyncio import AsyncSession, async_sessionmaker

from app.core.config import settings
from app.core.database import Base, build_async_engine, get_db
from app.core.security import mint_player_scope_token
from app.main import app


@pytest.fixture()
async def telemetry_client(tmp_path: Path) -> AsyncGenerator[AsyncClient, None]:
    """Provides isolated async DB & HTTP client for telemetry endpoint verification."""
    db_path = tmp_path / "test_edrath_telemetry.db"
    test_engine = build_async_engine(f"sqlite+aiosqlite:///{db_path}")
    async with test_engine.begin() as conn:
        await conn.run_sync(Base.metadata.create_all)

    session_factory = async_sessionmaker(test_engine, expire_on_commit=False)

    async def _override_get_db() -> AsyncGenerator[AsyncSession, None]:
        async with session_factory() as session:
            try:
                yield session
                await session.commit()
            except Exception:
                await session.rollback()
                raise

    app.dependency_overrides[get_db] = _override_get_db
    headers = {"X-API-Key": settings.api_token}

    async with AsyncClient(
        transport=ASGITransport(app=app),
        base_url="http://testserver",
        headers=headers,
    ) as client:
        yield client

    app.dependency_overrides.clear()
    await test_engine.dispose()


async def test_telemetry_batch_ingest_and_summary_aggregation(
    telemetry_client: AsyncClient,
) -> None:
    batch_payload = {
        "session_id": "sess_01_alpha",
        "chapter": 2,
        "events": [
            {
                "event_type": "NarrativeChoice",
                "event_name": "WeddingChoice",
                "payload": {"quest": "Quest.WeddingNotHappened", "choice": "Merge"},
                "timestamp_seconds": 12.5,
            },
            {
                "event_type": "ClockInstability",
                "event_name": "ClockSpike",
                "payload": {"region": 1, "amount": 22.5, "x": 100.0, "y": 200.0, "z": 50.0},
                "timestamp_seconds": 18.2,
            },
            {
                "event_type": "ClockInstability",
                "event_name": "ClockSpike",
                "payload": {"region": 1, "amount": 17.5, "x": 120.0, "y": 220.0, "z": 50.0},
                "timestamp_seconds": 25.0,
            },
            {
                "event_type": "EndingReached",
                "event_name": "UncomfortableTruth",
                "payload": {"ending": 4},
                "timestamp_seconds": 94.0,
            },
        ],
    }

    ingest_resp = await telemetry_client.post(
        "/api/v1/telemetry/playtester_one/batches",
        json=batch_payload,
    )
    assert ingest_resp.status_code == 201
    assert ingest_resp.json()["ingested_count"] == 4

    summary_resp = await telemetry_client.get("/api/v1/telemetry/playtester_one/summary")
    assert summary_resp.status_code == 200
    summary = summary_resp.json()
    assert summary["total_events"] == 4
    assert summary["distinct_sessions"] == 1
    assert summary["counts_by_type"]["ClockInstability"] == 2
    assert summary["endings_distribution"]["4"] == 1
    assert summary["instability_hotspots"][0]["region"] == 1
    assert summary["instability_hotspots"][0]["total_instability"] == 40.0
    assert summary["instability_hotspots"][0]["avg_amount"] == 20.0


async def test_telemetry_validation_and_bola_isolation(
    telemetry_client: AsyncClient,
) -> None:
    bad_resp = await telemetry_client.post(
        "/api/v1/telemetry/playtester_one/batches",
        json={
            "session_id": "sess_bad",
            "chapter": 1,
            "events": [
                {
                    "event_type": "UnknownEventType",
                    "event_name": "Bad",
                    "payload": {},
                    "timestamp_seconds": 1.0,
                }
            ],
        },
    )
    assert bad_resp.status_code == 422
    assert bad_resp.headers["content-type"].startswith("application/problem+json")

    scoped_token = mint_player_scope_token("playtester_one")
    forbidden_resp = await telemetry_client.get(
        "/api/v1/telemetry/other_player/summary",
        headers={"X-Player-Token": scoped_token},
    )
    assert forbidden_resp.status_code == 403
