from __future__ import annotations

from typing import Annotated

from fastapi import APIRouter, BackgroundTasks, Depends, Header, Query, status
from sqlalchemy.ext.asyncio import AsyncSession, async_sessionmaker

from app.core.database import get_db, get_session_factory
from app.core.security import (
    get_verified_player_id,
    mint_player_scope_token,
    validate_safe_identifier,
    verify_api_token,
)
from app.repositories.memory_repo import MemoryRepository
from app.schemas.memory import (
    CampaignExportResponse,
    CampaignImportRequest,
    CampaignImportResponse,
    CharacterContextResponse,
    DialogueTurnCreateRequest,
    DialogueTurnListResponse,
    DialogueTurnResponse,
    HybridMemoryQueryResponse,
    MemoryResetResponse,
    PlayerDetailResponse,
    PlayerDetailUpsertRequest,
    PlayerMemorySummaryResponse,
    PlayerScopeTokenResponse,
    PlayerWipeResponse,
    SaveSnapshotSyncRequest,
    SaveSnapshotSyncResponse,
    TemporalGraphEdgeUpsertRequest,
    TemporalGraphEdgeUpsertResponse,
    TimelineDiffResponse,
    WorldFactResponse,
    WorldFactUpsertRequest,
)
from app.services.memory_service import MemoryService, run_background_turn_extraction

router = APIRouter(prefix="/memory", tags=["Memory"])


def get_memory_service(db: Annotated[AsyncSession, Depends(get_db)]) -> MemoryService:
    """Injects transactional repository + domain memory service."""
    return MemoryService(MemoryRepository(db))


VerifiedPlayerId = Annotated[str, Depends(get_verified_player_id)]
MemorySvc = Annotated[MemoryService, Depends(get_memory_service)]
SessionFactoryDep = Annotated[async_sessionmaker[AsyncSession], Depends(get_session_factory)]


@router.post(
    "/{player_id}/turns",
    response_model=DialogueTurnResponse,
    status_code=status.HTTP_201_CREATED,
)
async def record_dialogue_turn(
    player_id: VerifiedPlayerId,
    payload: DialogueTurnCreateRequest,
    db: Annotated[AsyncSession, Depends(get_db)],
    background_tasks: BackgroundTasks,
    session_factory: SessionFactoryDep,
    idempotency_key: Annotated[str | None, Header(alias="Idempotency-Key")] = None,
) -> DialogueTurnResponse:
    """Logs a turn synchronously and extracts temporal knowledge-graph triples asynchronously."""
    repo = MemoryRepository(db)
    service = MemoryService(repo)
    response = await service.record_turn(player_id, payload, idempotency_key)
    captured_epoch = await repo.get_wipe_epoch(player_id)
    # Release DB write lock before FastAPI triggers BackgroundTasks on the same WAL file
    await db.commit()
    background_tasks.add_task(
        run_background_turn_extraction,
        session_factory,
        player_id,
        payload.character_id,
        payload.speaker,
        payload.utterance,
        payload.chapter,
        payload.timeline_state,
        captured_epoch,
    )
    return response


@router.put(
    "/{player_id}/world-facts",
    response_model=WorldFactResponse,
    status_code=status.HTTP_200_OK,
)
async def upsert_world_fact(
    player_id: VerifiedPlayerId,
    payload: WorldFactUpsertRequest,
    service: MemorySvc,
) -> WorldFactResponse:
    """Upserts an established canon world fact guarded by monotonic timeline mutation_version."""
    return await service.upsert_world_fact(player_id, payload)


@router.put(
    "/{player_id}/player-details",
    response_model=PlayerDetailResponse,
    status_code=status.HTTP_200_OK,
)
async def upsert_player_detail(
    player_id: VerifiedPlayerId,
    payload: PlayerDetailUpsertRequest,
    service: MemorySvc,
) -> PlayerDetailResponse:
    """Persists explicit details, promises, or identity choices shared by the player."""
    return await service.upsert_player_detail(player_id, payload)


@router.put(
    "/{player_id}/graph-facts",
    response_model=TemporalGraphEdgeUpsertResponse,
    status_code=status.HTTP_200_OK,
)
async def upsert_temporal_graph_fact(
    player_id: VerifiedPlayerId,
    payload: TemporalGraphEdgeUpsertRequest,
    service: MemorySvc,
) -> TemporalGraphEdgeUpsertResponse:
    """Records a bi-temporal narrative edge without destroying prior chapter history."""
    return await service.upsert_temporal_edge(player_id, payload)


@router.get(
    "/{player_id}/query",
    response_model=HybridMemoryQueryResponse,
    status_code=status.HTTP_200_OK,
)
async def query_bi_temporal_memory(
    player_id: VerifiedPlayerId,
    service: MemorySvc,
    q: Annotated[str, Query(min_length=1, max_length=300)],
    as_of_chapter: Annotated[int | None, Query(ge=1, le=1000)] = None,
    timeline_state: Annotated[str | None, Query(min_length=2, max_length=48)] = None,
    include_historical: bool = False,
    top_k: Annotated[int, Query(ge=1, le=50)] = 8,
) -> HybridMemoryQueryResponse:
    """Performs hybrid BM25 + dense vector RRF search with point-in-time chapter resolution."""
    return await service.query_hybrid_memory(
        player_id=player_id,
        query=q,
        as_of_chapter=as_of_chapter,
        timeline_state=timeline_state,
        include_historical=include_historical,
        top_k=top_k,
    )


@router.get(
    "/{player_id}/context/{character_id}",
    response_model=CharacterContextResponse,
    status_code=status.HTTP_200_OK,
)
async def fetch_character_memory_context(
    player_id: VerifiedPlayerId,
    character_id: str,
    service: MemorySvc,
    max_turns: Annotated[int, Query(ge=1, le=200)] = 12,
) -> CharacterContextResponse:
    """Returns cross-session character history, relationship state, world facts & details."""
    safe_char = validate_safe_identifier(character_id, "character_id")
    return await service.assemble_character_context(player_id, safe_char, max_turns=max_turns)


@router.post(
    "/{player_id}/sync-snapshot",
    response_model=SaveSnapshotSyncResponse,
    status_code=status.HTTP_200_OK,
)
async def sync_save_snapshot(
    player_id: VerifiedPlayerId,
    payload: SaveSnapshotSyncRequest,
    service: MemorySvc,
) -> SaveSnapshotSyncResponse:
    """Atomically syncs companion states, world facts, and temporal graph edges from an autosave."""
    return await service.sync_save_snapshot(player_id, payload)


@router.post(
    "/{player_id}/session-token",
    response_model=PlayerScopeTokenResponse,
    status_code=status.HTTP_200_OK,
)
async def issue_player_session_token(
    player_id: str,
    _api_token: Annotated[str, Depends(verify_api_token)],
) -> PlayerScopeTokenResponse:
    """Mints an HMAC-SHA256 X-Player-Token capability bound strictly to the requested player_id."""
    safe_player = validate_safe_identifier(player_id, "player_id")
    return PlayerScopeTokenResponse(
        player_id=safe_player,
        player_token=mint_player_scope_token(safe_player),
    )


@router.delete(
    "/{player_id}/characters/{character_id}",
    response_model=MemoryResetResponse,
    status_code=status.HTTP_200_OK,
)
async def reset_character_memory(
    player_id: VerifiedPlayerId,
    character_id: str,
    service: MemorySvc,
) -> MemoryResetResponse:
    """Clears episodic turns and relationship state for a character (e.g., timeline reset)."""
    safe_char = validate_safe_identifier(character_id, "character_id")
    return await service.reset_character_history(player_id, safe_char)


@router.get(
    "/{player_id}/summary",
    response_model=PlayerMemorySummaryResponse,
    status_code=status.HTTP_200_OK,
)
async def get_player_memory_summary(
    player_id: VerifiedPlayerId,
    service: MemorySvc,
) -> PlayerMemorySummaryResponse:
    """Returns O(log N) SQL count metrics and wipe_epoch for a player's cloud save slot."""
    return await service.get_player_memory_summary(player_id)


@router.get(
    "/{player_id}/turns",
    response_model=DialogueTurnListResponse,
    status_code=status.HTTP_200_OK,
)
async def list_player_dialogue_turns(
    player_id: VerifiedPlayerId,
    service: MemorySvc,
    character_id: Annotated[str | None, Query(min_length=2, max_length=64)] = None,
    offset: Annotated[int, Query(ge=0, le=100_000)] = 0,
    limit: Annotated[int, Query(ge=1, le=200)] = 25,
) -> DialogueTurnListResponse:
    """Returns paginated chronological dialogue turns optionally filtered by character_id."""
    safe_char = validate_safe_identifier(character_id, "character_id") if character_id else None
    return await service.list_paginated_turns(
        player_id=player_id,
        character_id=safe_char,
        offset=offset,
        limit=limit,
    )


@router.get(
    "/{player_id}/timeline-diff",
    response_model=TimelineDiffResponse,
    status_code=status.HTTP_200_OK,
)
async def diff_player_temporal_timeline(
    player_id: VerifiedPlayerId,
    service: MemorySvc,
    from_chapter: Annotated[int, Query(ge=1, le=1000)] = 1,
    to_chapter: Annotated[int, Query(ge=1, le=1000)] = 2,
    timeline_state: Annotated[str | None, Query(min_length=2, max_length=48)] = None,
) -> TimelineDiffResponse:
    """Audits ADDED/CHANGED/REMOVED knowledge-graph truths between two story chapters."""
    return await service.compute_timeline_diff(
        player_id=player_id,
        from_chapter=from_chapter,
        to_chapter=to_chapter,
        timeline_state=timeline_state,
    )


@router.get(
    "/{player_id}/export",
    response_model=CampaignExportResponse,
    status_code=status.HTTP_200_OK,
)
async def export_player_campaign_memory(
    player_id: VerifiedPlayerId,
    service: MemorySvc,
    include_historical: bool = True,
    max_turns: Annotated[int, Query(ge=1, le=2000)] = 500,
) -> CampaignExportResponse:
    """Exports the complete campaign memory bundle and telemetry count for portability/backup."""
    return await service.export_campaign_state(
        player_id=player_id,
        include_historical=include_historical,
        max_turns=max_turns,
    )


@router.post(
    "/{player_id}/import",
    response_model=CampaignImportResponse,
    status_code=status.HTTP_200_OK,
)
async def import_player_campaign_memory(
    player_id: VerifiedPlayerId,
    payload: CampaignImportRequest,
    service: MemorySvc,
) -> CampaignImportResponse:
    """Atomically restores a portable campaign bundle into a player's cloud save slot."""
    return await service.import_campaign_state(player_id=player_id, payload=payload)


@router.delete(
    "/{player_id}",
    response_model=PlayerWipeResponse,
    status_code=status.HTTP_200_OK,
)
async def wipe_player_save_slot(
    player_id: VerifiedPlayerId,
    service: MemorySvc,
) -> PlayerWipeResponse:
    """Atomically deletes all narrative memory, temporal edges, and telemetry for player_id."""
    return await service.wipe_player_slot(player_id)
