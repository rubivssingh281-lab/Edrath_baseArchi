from __future__ import annotations

from collections.abc import AsyncGenerator
from pathlib import Path

import pytest
from httpx import ASGITransport, AsyncClient
from sqlalchemy.ext.asyncio import AsyncSession, async_sessionmaker

from app.core.config import settings
from app.core.database import Base, build_async_engine, get_db, get_session_factory
from app.core.security import mint_player_scope_token, rate_limiter
from app.main import app
from app.repositories.memory_repo import MemoryRepository
from app.services.memory_service import run_background_turn_extraction


@pytest.fixture()
async def api_client(tmp_path: Path) -> AsyncGenerator[AsyncClient, None]:
    """Provides an isolated async SQLite DB and ASGI HTTP client per test."""
    db_path = tmp_path / "test_edrath_memory.db"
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

    def _override_session_factory() -> async_sessionmaker[AsyncSession]:
        return session_factory

    app.dependency_overrides[get_db] = _override_get_db
    app.dependency_overrides[get_session_factory] = _override_session_factory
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


async def test_bitemporal_graph_contradiction_and_point_in_time_recall(
    api_client: AsyncClient,
) -> None:
    # Chapter 1 truth
    ch1_resp = await api_client.put(
        "/api/v1/memory/temporal_hero/graph-facts",
        json={
            "subject": "VeylSanctumBridge",
            "predicate": "BRIDGE_STATUS",
            "object_value": "Intact",
            "fact_summary": (
                "The stone bridge across Veyl ravine stands intact under Iron Vanguard watch."
            ),
            "chapter": 1,
            "timeline_state": "PresentTimeline",
            "confidence": 1.0,
        },
    )
    assert ch1_resp.status_code == 200
    ch1_body = ch1_resp.json()
    assert ch1_body["superseded_previous_fact"] is False
    ch1_edge_id = ch1_body["active_edge"]["id"]

    # Chapter 3 contradicting evolution -> non-destructive invalidation of Ch.1 edge
    ch3_resp = await api_client.put(
        "/api/v1/memory/temporal_hero/graph-facts",
        json={
            "subject": "VeylSanctumBridge",
            "predicate": "BRIDGE_STATUS",
            "object_value": "Destroyed",
            "fact_summary": (
                "Ilyra shattered the stone bridge across Veyl ravine to sever the pursuit."
            ),
            "chapter": 3,
            "timeline_state": "PresentTimeline",
            "confidence": 0.98,
        },
    )
    assert ch3_resp.status_code == 200
    ch3_body = ch3_resp.json()
    assert ch3_body["superseded_previous_fact"] is True
    assert ch3_body["invalidated_edge_id"] == ch1_edge_id
    assert ch3_body["active_edge"]["valid_from_chapter"] == 3

    # Alternate timeline branch state stays isolated from PresentTimeline
    alt_resp = await api_client.put(
        "/api/v1/memory/temporal_hero/graph-facts",
        json={
            "subject": "VeylSanctumBridge",
            "predicate": "BRIDGE_STATUS",
            "object_value": "Crystallized",
            "fact_summary": (
                "In the rejected timeline the Veyl ravine bridge froze into amber glass."
            ),
            "chapter": 3,
            "timeline_state": "RejectedTimeline",
        },
    )
    assert alt_resp.status_code == 200

    # Point-in-time query: Chapter 1 -> Intact (no Chapter 3 leakage)
    q_ch1 = await api_client.get(
        "/api/v1/memory/temporal_hero/query",
        params={
            "q": "Veyl ravine bridge status",
            "as_of_chapter": 1,
            "timeline_state": "PresentTimeline",
        },
    )
    assert q_ch1.status_code == 200
    hits_ch1 = q_ch1.json()["hits"]
    assert len(hits_ch1) == 1
    assert "Intact" in hits_ch1[0]["content"]

    # Point-in-time query: Chapter 2 -> still Intact
    q_ch2 = await api_client.get(
        "/api/v1/memory/temporal_hero/query",
        params={
            "q": "Veyl ravine bridge status",
            "as_of_chapter": 2,
            "timeline_state": "PresentTimeline",
        },
    )
    assert "Intact" in q_ch2.json()["hits"][0]["content"]

    # Point-in-time query: Chapter 3 -> Destroyed
    q_ch3 = await api_client.get(
        "/api/v1/memory/temporal_hero/query",
        params={
            "q": "Veyl ravine bridge status",
            "as_of_chapter": 3,
            "timeline_state": "PresentTimeline",
        },
    )
    hits_ch3 = q_ch3.json()["hits"]
    assert len(hits_ch3) == 1
    assert "Destroyed" in hits_ch3[0]["content"]

    # Historical timeline audit sees both active and invalidated edges
    q_hist = await api_client.get(
        "/api/v1/memory/temporal_hero/query",
        params={
            "q": "Veyl ravine bridge status",
            "timeline_state": "PresentTimeline",
            "include_historical": True,
        },
    )
    hist_hits = q_hist.json()["hits"]
    assert any(not h["is_active"] and "Intact" in h["content"] for h in hist_hits)
    assert any(h["is_active"] and "Destroyed" in h["content"] for h in hist_hits)


async def test_hybrid_rrf_ranking_and_background_turn_extraction(
    api_client: AsyncClient,
) -> None:
    turn_resp = await api_client.post(
        "/api/v1/memory/rrf_explorer/turns",
        json={
            "character_id": "Ilyra",
            "speaker": "Kael",
            "utterance": "I swore to protect Maevra inside the flooded crypt.",
            "loyalty_delta": 12.0,
            "chapter": 2,
            "timeline_state": "PresentTimeline",
        },
    )
    assert turn_resp.status_code == 201

    # Add unrelated noise fact to validate ranking specificity
    await api_client.put(
        "/api/v1/memory/rrf_explorer/world-facts",
        json={
            "fact_tag": "Lore.OrchardWeather",
            "statement": "Ash frost blankets the western wheat granary.",
            "mutation_version": 1,
            "region": "Ashvale",
        },
    )

    q_resp = await api_client.get(
        "/api/v1/memory/rrf_explorer/query",
        params={"q": "swore protect Maevra crypt", "top_k": 5},
    )
    assert q_resp.status_code == 200
    data = q_resp.json()
    assert data["total_candidates_evaluated"] >= 3
    assert len(data["hits"]) >= 1
    top_hit = data["hits"][0]
    assert "Maevra" in top_hit["content"]
    assert top_hit["rrf_score"] > 0.0
    assert top_hit["vector_score"] > 0.0
    assert top_hit["lexical_score"] > 0.0
    assert any(h["source_type"] == "graph_edge" for h in data["hits"])


async def test_hmac_player_scope_token_enforces_bola_isolation(
    api_client: AsyncClient,
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    alpha_token = mint_player_scope_token("player_alpha")

    ok_resp = await api_client.get(
        "/api/v1/memory/player_alpha/context/Ilyra",
        headers={"X-Player-Token": alpha_token},
    )
    assert ok_resp.status_code == 200

    # Cross-player path spoofing with valid API key + player_alpha scope token must return 403
    bola_resp = await api_client.get(
        "/api/v1/memory/player_beta/context/Ilyra",
        headers={"X-Player-Token": alpha_token},
    )
    assert bola_resp.status_code == 403
    assert bola_resp.headers["content-type"].startswith("application/problem+json")

    monkeypatch.setattr(settings, "require_player_scope_token", True)
    missing_scope_resp = await api_client.get("/api/v1/memory/player_beta/context/Ilyra")
    assert missing_scope_resp.status_code == 403


async def test_atomic_save_snapshot_sync_and_session_token_endpoint(
    api_client: AsyncClient,
) -> None:
    token_resp = await api_client.post("/api/v1/memory/snapshot_hero/session-token")
    assert token_resp.status_code == 200
    player_token = token_resp.json()["player_token"]

    # Sync complete autosave state in one atomic call using minted X-Player-Token
    snapshot_payload = {
        "chapter": 4,
        "timeline_state": "PresentTimeline",
        "settlement_day": 6,
        "loop_broken": True,
        "pruned_futures_count": 3,
        "companions": [
            {
                "character_id": "Ilyra",
                "loyalty": 88.0,
                "suspicion": 5.0,
                "emotional_stance": "Devoted",
            }
        ],
        "world_facts": [
            {
                "fact_tag": "Story.Act1.LoopBroken",
                "statement": "The eighth dawn arrived cleanly after breaking the Veyl crypt bell.",
                "mutation_version": 3,
                "region": "Veyl",
            }
        ],
        "graph_edges": [
            {
                "subject": "Act1Settlement",
                "predicate": "LOOP_STATUS",
                "object_value": "Broken",
                "fact_summary": "Kael shattered the 7-day settlement loop.",
                "chapter": 4,
                "timeline_state": "PresentTimeline",
                "confidence": 1.0,
            }
        ],
    }

    sync_resp = await api_client.post(
        "/api/v1/memory/snapshot_hero/sync-snapshot",
        json=snapshot_payload,
        headers={"X-Player-Token": player_token},
    )
    assert sync_resp.status_code == 200
    body = sync_resp.json()
    assert body["synced_companions"] == 1
    assert body["synced_world_facts"] == 1
    assert body["synced_graph_edges"] == 1

    # Verify restored context reflects atomic sync immediately
    ctx_resp = await api_client.get(
        "/api/v1/memory/snapshot_hero/context/Ilyra",
        headers={"X-Player-Token": player_token},
    )
    assert ctx_resp.status_code == 200
    ctx = ctx_resp.json()
    assert ctx["character_state"]["loyalty"] == 88.0
    assert ctx["character_state"]["emotional_stance"] == "Devoted"
    assert any(d["detail_key"] == "campaign_checkpoint" for d in ctx["player_details"])
    assert any(e["object_value"] == "Broken" for e in ctx["active_graph_edges"])
    assert ctx_resp.headers["x-content-type-options"] == "nosniff"
    assert ctx_resp.headers["cache-control"] == "no-store"
    assert float(ctx_resp.headers["x-process-time-ms"]) >= 0.0


async def test_campaign_export_and_atomic_slot_wipe(api_client: AsyncClient) -> None:
    hero_token = mint_player_scope_token("export_hero")
    other_token = mint_player_scope_token("other_hero")
    hero_headers = {"X-Player-Token": hero_token}
    other_headers = {"X-Player-Token": other_token}

    # Seed neighbor save slot to prove slot wipe stays strictly tenant-isolated
    seed_other = await api_client.post(
        "/api/v1/memory/other_hero/turns",
        json={
            "character_id": "Ilyra",
            "speaker": "Kael",
            "utterance": "Do not erase my timeline!",
            "chapter": 1,
        },
        headers=other_headers,
    )
    assert seed_other.status_code == 201

    # Seed turns, companion state, world fact, player detail, historical+active edges & telemetry
    t_resp = await api_client.post(
        "/api/v1/memory/export_hero/turns",
        json={
            "character_id": "Maevra",
            "speaker": "Kael",
            "utterance": "I still carry your locket from Veyl.",
            "loyalty_delta": 14.0,
            "chapter": 1,
        },
        headers=hero_headers,
    )
    assert t_resp.status_code == 201

    sync_resp = await api_client.post(
        "/api/v1/memory/export_hero/sync-snapshot",
        json={
            "chapter": 3,
            "settlement_day": 5,
            "companions": [
                {
                    "character_id": "Maevra",
                    "loyalty": 76.0,
                    "suspicion": 10.0,
                    "emotional_stance": "Devoted",
                }
            ],
            "world_facts": [
                {
                    "fact_tag": "Quest.Wedding.Outcome",
                    "statement": "Kael severed the illusory wedding timeline cleanly.",
                    "mutation_version": 2,
                    "region": "Veyl",
                }
            ],
            "graph_edges": [
                {
                    "subject": "KingMonument",
                    "predicate": "CONFESSION_STATUS",
                    "object_value": "Sealed",
                    "fact_summary": "The royal plaque stayed sealed in Chapter 1.",
                    "chapter": 1,
                    "timeline_state": "PresentTimeline",
                },
                {
                    "subject": "KingMonument",
                    "predicate": "CONFESSION_STATUS",
                    "object_value": "Exposed",
                    "fact_summary": "Kael exposed the erased royal accomplice in Chapter 3.",
                    "chapter": 3,
                    "timeline_state": "PresentTimeline",
                },
            ],
        },
        headers=hero_headers,
    )
    assert sync_resp.status_code == 200
    assert sync_resp.json()["superseded_edges"] == 1

    telem_resp = await api_client.post(
        "/api/v1/telemetry/export_hero/batches",
        json={
            "session_id": "sess_export_01",
            "chapter": 3,
            "events": [
                {
                    "event_type": "NarrativeChoice",
                    "event_name": "KingMonument_Exposed",
                    "payload": {"bExposed": True},
                    "timestamp_seconds": 42.5,
                }
            ],
        },
        headers=hero_headers,
    )
    assert telem_resp.status_code == 201

    # Export full campaign (historical edges included by default)
    export_full = await api_client.get(
        "/api/v1/memory/export_hero/export",
        headers=hero_headers,
    )
    assert export_full.status_code == 200
    exported = export_full.json()
    assert exported["player_id"] == "export_hero"
    assert len(exported["character_states"]) == 1
    assert exported["character_states"][0]["character_id"] == "Maevra"
    assert len(exported["dialogue_turns"]) >= 1
    assert len(exported["world_facts"]) == 1
    assert any(d["detail_key"] == "campaign_checkpoint" for d in exported["player_details"])
    assert len(exported["temporal_graph_edges"]) >= 2
    assert exported["telemetry_events_count"] == 1

    # Active-only export filters out superseded Chapter 1 edge
    export_active = await api_client.get(
        "/api/v1/memory/export_hero/export",
        params={"include_historical": False},
        headers=hero_headers,
    )
    assert export_active.status_code == 200
    assert all(
        e["valid_to_chapter"] is None for e in export_active.json()["temporal_graph_edges"]
    )

    # BOLA check: export_hero token must not export or wipe other_hero
    bola_export = await api_client.get(
        "/api/v1/memory/other_hero/export",
        headers=hero_headers,
    )
    assert bola_export.status_code == 403
    bola_wipe = await api_client.delete(
        "/api/v1/memory/other_hero",
        headers=hero_headers,
    )
    assert bola_wipe.status_code == 403

    # Atomic save-slot wipe clears all 6 tables for export_hero
    wipe_resp = await api_client.delete(
        "/api/v1/memory/export_hero",
        headers=hero_headers,
    )
    assert wipe_resp.status_code == 200
    wipe_counts = wipe_resp.json()
    assert wipe_counts["player_id"] == "export_hero"
    assert wipe_counts["deleted_character_states"] == 1
    assert wipe_counts["deleted_dialogue_turns"] >= 1
    assert wipe_counts["deleted_world_facts"] == 1
    assert wipe_counts["deleted_player_details"] >= 1
    assert wipe_counts["deleted_temporal_edges"] >= 2
    assert wipe_counts["deleted_telemetry_events"] == 1

    # Re-export confirms empty save slot
    after_wipe = await api_client.get(
        "/api/v1/memory/export_hero/export",
        headers=hero_headers,
    )
    assert after_wipe.status_code == 200
    empty_export = after_wipe.json()
    assert empty_export["character_states"] == []
    assert empty_export["dialogue_turns"] == []
    assert empty_export["world_facts"] == []
    assert empty_export["player_details"] == []
    assert empty_export["temporal_graph_edges"] == []
    assert empty_export["telemetry_events_count"] == 0

    # Neighbor save slot remains completely intact
    other_export = await api_client.get(
        "/api/v1/memory/other_hero/export",
        headers=other_headers,
    )
    assert other_export.status_code == 200
    assert len(other_export.json()["dialogue_turns"]) == 1


async def test_campaign_import_roundtrip_and_wipe_epoch_race_guard(
    api_client: AsyncClient,
) -> None:
    hero_token = mint_player_scope_token("import_hero")
    other_token = mint_player_scope_token("stranger_hero")
    hero_headers = {"X-Player-Token": hero_token}

    # Build a full campaign payload matching exported fields (including historical edge)
    import_payload = {
        "replace_existing": True,
        "character_states": [
            {
                "character_id": "Ilyra",
                "loyalty": 84.0,
                "suspicion": 6.0,
                "emotional_stance": "Devoted",
                "rolling_summary": "Survived the crypt loop and forged an oath at Veyl.",
            }
        ],
        "dialogue_turns": [
            {
                "character_id": "Ilyra",
                "speaker": "Kael",
                "utterance": "We will break the seven-day bell together.",
                "loyalty_delta": 10.0,
                "suspicion_delta": 0.0,
            }
        ],
        "world_facts": [
            {
                "fact_tag": "Story.Act1.LoopBroken",
                "statement": "The eighth dawn broke cleanly above the settlement.",
                "mutation_version": 2,
                "region": "Veyl",
            }
        ],
        "player_details": [
            {
                "detail_key": "promised_oath",
                "detail_value": "Preserve Maevra's locket",
                "category": "PlayerVow",
            }
        ],
        "temporal_graph_edges": [
            {
                "subject": "CryptBell",
                "predicate": "BELL_STATE",
                "object_value": "Intact",
                "fact_summary": "In Chapter 1 the crypt bell tolls endlessly.",
                "timeline_state": "PresentTimeline",
                "valid_from_chapter": 1,
                "valid_to_chapter": 2,
                "confidence": 0.95,
            },
            {
                "subject": "CryptBell",
                "predicate": "BELL_STATE",
                "object_value": "Shattered",
                "fact_summary": "In Chapter 2 Kael shattered the crypt bell.",
                "timeline_state": "PresentTimeline",
                "valid_from_chapter": 2,
                "valid_to_chapter": None,
                "confidence": 1.0,
            },
        ],
    }

    # BOLA check: stranger token cannot import into import_hero
    bola_import = await api_client.post(
        "/api/v1/memory/import_hero/import",
        json=import_payload,
        headers={"X-Player-Token": other_token},
    )
    assert bola_import.status_code == 403

    imp_resp = await api_client.post(
        "/api/v1/memory/import_hero/import",
        json=import_payload,
        headers=hero_headers,
    )
    assert imp_resp.status_code == 200
    imp_body = imp_resp.json()
    assert imp_body["imported_character_states"] == 1
    assert imp_body["imported_dialogue_turns"] == 1
    assert imp_body["imported_world_facts"] == 1
    assert imp_body["imported_player_details"] == 1
    assert imp_body["imported_temporal_edges"] == 2

    # Export immediately verifies restored loyalty wasn't double-counted and historical edge kept
    exp_resp = await api_client.get(
        "/api/v1/memory/import_hero/export",
        headers=hero_headers,
    )
    assert exp_resp.status_code == 200
    exp = exp_resp.json()
    assert exp["character_states"][0]["loyalty"] == 84.0
    assert len(exp["dialogue_turns"]) == 1
    assert len(exp["temporal_graph_edges"]) == 2
    assert any(e["valid_to_chapter"] == 2 for e in exp["temporal_graph_edges"])
    assert any(e["valid_to_chapter"] is None for e in exp["temporal_graph_edges"])

    # Verify stale background extraction captured before DELETE /{player_id} is aborted by epoch
    session_factory = app.dependency_overrides[get_session_factory]()
    async with session_factory() as db:
        captured_epoch = await MemoryRepository(db).get_wipe_epoch("import_hero")

    wipe_resp = await api_client.delete("/api/v1/memory/import_hero", headers=hero_headers)
    assert wipe_resp.status_code == 200

    # Simulate delayed in-flight BackgroundTasks firing after slot wipe completed
    await run_background_turn_extraction(
        session_factory=session_factory,
        player_id="import_hero",
        character_id="Ilyra",
        speaker="Kael",
        utterance="I swore to guard Maevra after the wipe.",
        chapter=3,
        timeline_state="PresentTimeline",
        expected_wipe_epoch=captured_epoch,
    )

    after_stale = await api_client.get(
        "/api/v1/memory/import_hero/export",
        headers=hero_headers,
    )
    assert after_stale.status_code == 200
    assert after_stale.json()["temporal_graph_edges"] == []


async def test_slot_summary_request_id_and_rate_limiter(api_client: AsyncClient) -> None:
    hero_token = mint_player_scope_token("summary_hero")
    other_token = mint_player_scope_token("other_hero")
    hero_headers = {"X-Player-Token": hero_token}

    # Import seeded campaign containing active + historical edge
    imp = await api_client.post(
        "/api/v1/memory/summary_hero/import",
        json={
            "replace_existing": True,
            "character_states": [{"character_id": "Senn", "loyalty": 65.0}],
            "dialogue_turns": [
                {"character_id": "Senn", "speaker": "Kael", "utterance": "Watch the ridge."}
            ],
            "world_facts": [
                {"fact_tag": "Lore.NhalGate", "statement": "The gate opened.", "region": "Nhal"}
            ],
            "player_details": [
                {"detail_key": "stance", "detail_value": "Cautious", "category": "Profile"}
            ],
            "temporal_graph_edges": [
                {
                    "subject": "NhalGate",
                    "predicate": "GATE_STATE",
                    "object_value": "Locked",
                    "fact_summary": "Ch.1 gate locked.",
                    "valid_from_chapter": 1,
                    "valid_to_chapter": 2,
                },
                {
                    "subject": "NhalGate",
                    "predicate": "GATE_STATE",
                    "object_value": "Open",
                    "fact_summary": "Ch.2 gate opened.",
                    "valid_from_chapter": 2,
                },
            ],
        },
        headers=hero_headers,
    )
    assert imp.status_code == 200

    # Caller X-Request-Id is propagated cleanly; BOLA rejected across tenant boundary
    custom_req_id = "edrath-stage9-req-001"
    summary_resp = await api_client.get(
        "/api/v1/memory/summary_hero/summary",
        headers={**hero_headers, "X-Request-Id": custom_req_id},
    )
    assert summary_resp.status_code == 200
    assert summary_resp.headers["x-request-id"] == custom_req_id
    s = summary_resp.json()
    assert s["player_id"] == "summary_hero"
    assert s["character_states_count"] == 1
    assert s["dialogue_turns_count"] == 1
    assert s["world_facts_count"] == 1
    assert s["player_details_count"] == 1
    assert s["active_graph_edges_count"] == 1
    assert s["historical_graph_edges_count"] == 1
    assert s["wipe_epoch"] == 1

    bola_summary = await api_client.get(
        "/api/v1/memory/summary_hero/summary",
        headers={"X-Player-Token": other_token},
    )
    assert bola_summary.status_code == 403

    # Verify sliding-window rate limiter emits RFC 9457 429 + Retry-After, skips probes
    prev_limit = settings.rate_limit_requests_per_minute
    rate_limiter.reset()
    settings.rate_limit_requests_per_minute = 5
    try:
        for _ in range(5):
            ok_resp = await api_client.get(
                "/api/v1/memory/summary_hero/summary",
                headers=hero_headers,
            )
            assert ok_resp.status_code == 200

        throttled = await api_client.get(
            "/api/v1/memory/summary_hero/summary",
            headers=hero_headers,
        )
        assert throttled.status_code == 429
        assert throttled.headers["content-type"].startswith("application/problem+json")
        assert int(throttled.headers["retry-after"]) >= 1
        assert throttled.json()["title"] == "Too Many Requests"

        # Health probe remains unthrottled during API overload
        health = await api_client.get("/healthz")
        assert health.status_code == 200
    finally:
        settings.rate_limit_requests_per_minute = prev_limit
        rate_limiter.reset()


async def test_timeline_diff_and_paginated_turns_endpoints(api_client: AsyncClient) -> None:
    hero_token = mint_player_scope_token("diff_hero")
    other_token = mint_player_scope_token("other_hero")
    hero_headers = {"X-Player-Token": hero_token}

    # Seed Chapter 1 -> Chapter 3 evolution + 3 paginated dialogue turns
    imp = await api_client.post(
        "/api/v1/memory/diff_hero/import",
        json={
            "replace_existing": True,
            "dialogue_turns": [
                {"character_id": "Ilyra", "speaker": "Kael", "utterance": "Turn one."},
                {"character_id": "Ilyra", "speaker": "Ilyra", "utterance": "Turn two."},
                {"character_id": "Ilyra", "speaker": "Kael", "utterance": "Turn three."},
                {"character_id": "Orren", "speaker": "Orren", "utterance": "Hold the watch."},
            ],
            "temporal_graph_edges": [
                {
                    "subject": "CryptBell",
                    "predicate": "BELL_STATE",
                    "object_value": "Intact",
                    "fact_summary": "Ch.1 bell intact.",
                    "valid_from_chapter": 1,
                    "valid_to_chapter": 2,
                },
                {
                    "subject": "CryptBell",
                    "predicate": "BELL_STATE",
                    "object_value": "Shattered",
                    "fact_summary": "Ch.2 bell shattered.",
                    "valid_from_chapter": 2,
                },
                {
                    "subject": "IllusionVow",
                    "predicate": "STATUS",
                    "object_value": "Active",
                    "fact_summary": "Ch.1 binding vow held until Ch.2.",
                    "valid_from_chapter": 1,
                    "valid_to_chapter": 2,
                },
                {
                    "subject": "SecretArchive",
                    "predicate": "DISCOVERY",
                    "object_value": "Revealed",
                    "fact_summary": "Discovered beneath Veyl in Ch.3.",
                    "valid_from_chapter": 3,
                },
            ],
        },
        headers=hero_headers,
    )
    assert imp.status_code == 200

    diff_resp = await api_client.get(
        "/api/v1/memory/diff_hero/timeline-diff",
        params={"from_chapter": 1, "to_chapter": 3},
        headers=hero_headers,
    )
    assert diff_resp.status_code == 200
    diff = diff_resp.json()
    assert diff["total_changes"] == 3
    assert diff["added_count"] == 1
    assert diff["changed_count"] == 1
    assert diff["removed_count"] == 1
    by_subj = {item["subject"]: item for item in diff["items"]}
    assert by_subj["CryptBell"]["change_type"] == "CHANGED"
    assert by_subj["CryptBell"]["before_object"] == "Intact"
    assert by_subj["CryptBell"]["after_object"] == "Shattered"
    assert by_subj["IllusionVow"]["change_type"] == "REMOVED"
    assert by_subj["SecretArchive"]["change_type"] == "ADDED"

    # Paginated dialogue turns filter by character_id with exact total_count
    turns_resp = await api_client.get(
        "/api/v1/memory/diff_hero/turns",
        params={"character_id": "Ilyra", "offset": 1, "limit": 1},
        headers=hero_headers,
    )
    assert turns_resp.status_code == 200
    t_body = turns_resp.json()
    assert t_body["total_count"] == 3
    assert len(t_body["items"]) == 1
    assert t_body["items"][0]["utterance"] == "Turn two."

    # BOLA check against cross-tenant timeline diff access
    bola_diff = await api_client.get(
        "/api/v1/memory/diff_hero/timeline-diff",
        headers={"X-Player-Token": other_token},
    )
    assert bola_diff.status_code == 403
