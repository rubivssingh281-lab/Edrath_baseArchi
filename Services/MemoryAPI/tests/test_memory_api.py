from __future__ import annotations

from collections.abc import AsyncGenerator
from pathlib import Path

import pytest
from httpx import ASGITransport, AsyncClient
from sqlalchemy.ext.asyncio import AsyncSession, async_sessionmaker, create_async_engine

from app.core.config import settings
from app.core.database import Base, get_db
from app.main import app


@pytest.fixture()
async def api_client(tmp_path: Path) -> AsyncGenerator[AsyncClient, None]:
    """Provides an isolated async SQLite DB and ASGI HTTP client per test."""
    db_path = tmp_path / "test_edrath_memory.db"
    test_engine = create_async_engine(f"sqlite+aiosqlite:///{db_path}")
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


async def test_health_probes(api_client: AsyncClient) -> None:
    resp = await api_client.get("/healthz")
    assert resp.status_code == 200
    assert resp.json()["status"] == "ok"

    ready = await api_client.get("/readyz")
    assert ready.status_code == 200
    assert ready.json()["status"] == "ready"


async def test_authentication_and_rfc9457_problem_details(api_client: AsyncClient) -> None:
    unauth = await api_client.get(
        "/api/v1/memory/player_01/context/Ilyra",
        headers={"X-API-Key": "wrong-token"},
    )
    assert unauth.status_code == 401
    assert unauth.headers["content-type"].startswith("application/problem+json")
    body = unauth.json()
    assert body["status"] == 401
    assert body["title"] == "Request Error"

    # Extra unknown field must trigger strict 422 RFC 9457 rejection
    bad_payload = await api_client.post(
        "/api/v1/memory/player_01/turns",
        json={
            "character_id": "Ilyra",
            "speaker": "Kael",
            "utterance": "Tell me about Veyl.",
            "unexpected_field": "inject",
        },
    )
    assert bad_payload.status_code == 422
    assert bad_payload.headers["content-type"].startswith("application/problem+json")


async def test_cross_session_story_world_and_player_memory_persistence(
    api_client: AsyncClient,
) -> None:
    # Session 1: Player talks to Ilyra, shares personal name, and mutates a world fact
    turn_resp = await api_client.post(
        "/api/v1/memory/kael_save_01/turns",
        json={
            "character_id": "Ilyra",
            "speaker": "Kael",
            "utterance": "I remember the executioner blade notch in my house.",
            "loyalty_delta": 10.0,
            "suspicion_delta": 15.0,
        },
        headers={"Idempotency-Key": "turn-001"},
    )
    assert turn_resp.status_code == 201

    detail_resp = await api_client.put(
        "/api/v1/memory/kael_save_01/player-details",
        json={
            "detail_key": "sworn_promise",
            "detail_value": "Spared Maevra and promised to restore her erased marriage.",
            "category": "CompanionPact",
        },
    )
    assert detail_resp.status_code == 200

    fact_resp = await api_client.put(
        "/api/v1/memory/kael_save_01/world-facts",
        json={
            "fact_tag": "Story.Act1.CryptTwistRevealed",
            "statement": (
                "The settlement priest died 114 years ago; the village loops every 7 days."
            ),
            "mutation_version": 2,
            "region": "Veyl",
        },
    )
    assert fact_resp.status_code == 200

    # Session 2: Verify full context restoration for Ilyra
    ctx_resp = await api_client.get("/api/v1/memory/kael_save_01/context/Ilyra")
    assert ctx_resp.status_code == 200
    ctx = ctx_resp.json()

    assert ctx["character_state"]["loyalty"] == 60.0
    assert ctx["character_state"]["suspicion"] == 25.0
    assert len(ctx["recent_turns"]) == 1
    assert "executioner blade notch" in ctx["recent_turns"][0]["utterance"]
    assert len(ctx["world_facts"]) == 1
    assert ctx["world_facts"][0]["fact_tag"] == "Story.Act1.CryptTwistRevealed"
    assert len(ctx["player_details"]) == 1
    assert ctx["player_details"][0]["detail_key"] == "sworn_promise"


async def test_idempotency_monotonic_world_fact_and_player_isolation(
    api_client: AsyncClient,
) -> None:
    # Retry with same Idempotency-Key must not double-insert or double-apply loyalty
    for _ in range(2):
        r = await api_client.post(
            "/api/v1/memory/player_alpha/turns",
            json={
                "character_id": "Senn",
                "speaker": "Senn",
                "utterance": "Watch your left flank in 0.8 seconds!",
                "loyalty_delta": 15.0,
                "suspicion_delta": -5.0,
            },
            headers={"Idempotency-Key": "dedupe-senn-1"},
        )
        assert r.status_code == 201

    ctx_alpha = (await api_client.get("/api/v1/memory/player_alpha/context/Senn")).json()
    assert len(ctx_alpha["recent_turns"]) == 1
    assert ctx_alpha["character_state"]["loyalty"] == 65.0

    # Different player must stay isolated (BOLA boundary)
    ctx_beta = (await api_client.get("/api/v1/memory/player_beta/context/Senn")).json()
    assert len(ctx_beta["recent_turns"]) == 0
    assert ctx_beta["character_state"]["loyalty"] == 50.0

    # Monotonic world fact: v2 succeeds, stale v1 does NOT overwrite v2
    await api_client.put(
        "/api/v1/memory/player_alpha/world-facts",
        json={
            "fact_tag": "Quest.BuriedFuture",
            "statement": "Farmer remembered as a loving father.",
            "mutation_version": 2,
            "region": "Veyl",
        },
    )
    stale_resp = await api_client.put(
        "/api/v1/memory/player_alpha/world-facts",
        json={
            "fact_tag": "Quest.BuriedFuture",
            "statement": "Stale v1 description that must be ignored.",
            "mutation_version": 1,
            "region": "Veyl",
        },
    )
    assert stale_resp.status_code == 200
    assert stale_resp.json()["mutation_version"] == 2
    assert stale_resp.json()["statement"] == "Farmer remembered as a loving father."


async def test_rolling_summary_compaction_and_reset(api_client: AsyncClient) -> None:
    total_turns = settings.summary_compaction_threshold + 2
    for idx in range(total_turns):
        resp = await api_client.post(
            "/api/v1/memory/compaction_user/turns",
            json={
                "character_id": "Orren",
                "speaker": "Orren" if idx % 2 == 0 else "Kael",
                "utterance": f"Archive record fragment #{idx}",
                "loyalty_delta": 1.0,
            },
        )
        assert resp.status_code == 201

    ctx = (await api_client.get("/api/v1/memory/compaction_user/context/Orren?max_turns=50")).json()
    assert ctx["character_state"]["rolling_summary"] != ""
    assert "Archive record fragment #0" in ctx["character_state"]["rolling_summary"]
    assert len(ctx["recent_turns"]) < total_turns

    reset_resp = await api_client.delete("/api/v1/memory/compaction_user/characters/Orren")
    assert reset_resp.status_code == 200
    assert reset_resp.json()["deleted_turns"] == len(ctx["recent_turns"])
