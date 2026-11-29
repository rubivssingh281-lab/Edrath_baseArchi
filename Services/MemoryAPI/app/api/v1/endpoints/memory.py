from __future__ import annotations

from typing import Annotated

from fastapi import APIRouter, Depends, Header, Query, status
from sqlalchemy.ext.asyncio import AsyncSession

from app.core.database import get_db
from app.core.security import get_verified_player_id, validate_safe_identifier
from app.repositories.memory_repo import MemoryRepository
from app.schemas.memory import (
    CharacterContextResponse,
    DialogueTurnCreateRequest,
    DialogueTurnResponse,
    MemoryResetResponse,
    PlayerDetailResponse,
    PlayerDetailUpsertRequest,
    WorldFactResponse,
    WorldFactUpsertRequest,
)
from app.services.memory_service import MemoryService

router = APIRouter(prefix="/memory", tags=["Memory"])


def get_memory_service(db: Annotated[AsyncSession, Depends(get_db)]) -> MemoryService:
    """Injects transactional repository + domain memory service."""
    return MemoryService(MemoryRepository(db))


VerifiedPlayerId = Annotated[str, Depends(get_verified_player_id)]
MemorySvc = Annotated[MemoryService, Depends(get_memory_service)]


@router.post(
    "/{player_id}/turns",
    response_model=DialogueTurnResponse,
    status_code=status.HTTP_201_CREATED,
)
async def record_dialogue_turn(
    player_id: VerifiedPlayerId,
    payload: DialogueTurnCreateRequest,
    service: MemorySvc,
    idempotency_key: Annotated[str | None, Header(alias="Idempotency-Key")] = None,
) -> DialogueTurnResponse:
    """Logs a character conversation turn and updates persistent relationship stance."""
    return await service.record_turn(player_id, payload, idempotency_key)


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
