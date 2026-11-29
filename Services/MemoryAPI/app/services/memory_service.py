from __future__ import annotations

from datetime import UTC, datetime

from app.core.config import settings
from app.repositories.memory_repo import MemoryRepository
from app.schemas.memory import (
    CharacterContextResponse,
    CharacterMemoryStateResponse,
    DialogueTurnCreateRequest,
    DialogueTurnResponse,
    MemoryResetResponse,
    PlayerDetailResponse,
    PlayerDetailUpsertRequest,
    WorldFactResponse,
    WorldFactUpsertRequest,
)


def _derive_emotional_stance(loyalty: float, suspicion: float, override: str | None) -> str:
    if override:
        return override
    if suspicion >= 85.0:
        return "HostileDefecting"
    if suspicion >= 50.0:
        return "Suspicious"
    if loyalty >= 75.0:
        return "Devoted"
    if loyalty <= 25.0:
        return "Estranged"
    return "GuardedAlly"


class MemoryService:
    """Domain orchestrator managing episodic story retention, compaction, and context assembly."""

    def __init__(self, repo: MemoryRepository) -> None:
        self._repo = repo

    async def record_turn(
        self,
        player_id: str,
        payload: DialogueTurnCreateRequest,
        idempotency_key: str | None = None,
    ) -> DialogueTurnResponse:
        if idempotency_key:
            existing = await self._repo.get_turn_by_idempotency(player_id, idempotency_key)
            if existing is not None:
                return DialogueTurnResponse.model_validate(existing)

        state = await self._repo.get_or_create_character_state(player_id, payload.character_id)
        turn = await self._repo.insert_dialogue_turn(
            player_id=player_id,
            character_id=payload.character_id,
            speaker=payload.speaker,
            utterance=payload.utterance,
            loyalty_delta=payload.loyalty_delta,
            suspicion_delta=payload.suspicion_delta,
            idempotency_key=idempotency_key,
        )

        state.loyalty = max(0.0, min(100.0, state.loyalty + payload.loyalty_delta))
        state.suspicion = max(0.0, min(100.0, state.suspicion + payload.suspicion_delta))
        state.emotional_stance = _derive_emotional_stance(
            state.loyalty,
            state.suspicion,
            payload.emotional_stance,
        )
        state.updated_at = datetime.now(UTC)

        await self._compact_rolling_summary_if_needed(player_id, payload.character_id)
        return DialogueTurnResponse.model_validate(turn)

    async def _compact_rolling_summary_if_needed(self, player_id: str, character_id: str) -> None:
        total = await self._repo.count_turns_for_character(player_id, character_id)
        if total <= settings.summary_compaction_threshold:
            return

        # Compact oldest overflow turns into rolling_summary to keep long-campaign context bounded
        overflow = total - settings.summary_compaction_threshold + 4
        oldest = await self._repo.list_oldest_turns(player_id, character_id, limit=overflow)
        if not oldest:
            return

        state = await self._repo.get_or_create_character_state(player_id, character_id)
        digests = [f"{item.speaker}: {item.utterance[:140]}" for item in oldest]
        combined = " | ".join(filter(None, [state.rolling_summary, *digests]))
        # Keep rolling summary bounded so context window budgets stay predictable
        state.rolling_summary = combined[-2400:]
        state.updated_at = datetime.now(UTC)

        await self._repo.delete_turns_by_ids(player_id, [item.id for item in oldest])

    async def upsert_world_fact(
        self,
        player_id: str,
        payload: WorldFactUpsertRequest,
    ) -> WorldFactResponse:
        record = await self._repo.upsert_world_fact(
            player_id=player_id,
            fact_tag=payload.fact_tag,
            statement=payload.statement,
            mutation_version=payload.mutation_version,
            region=payload.region,
        )
        return WorldFactResponse.model_validate(record)

    async def upsert_player_detail(
        self,
        player_id: str,
        payload: PlayerDetailUpsertRequest,
    ) -> PlayerDetailResponse:
        record = await self._repo.upsert_player_detail(
            player_id=player_id,
            detail_key=payload.detail_key,
            detail_value=payload.detail_value,
            category=payload.category,
        )
        return PlayerDetailResponse.model_validate(record)

    async def assemble_character_context(
        self,
        player_id: str,
        character_id: str,
        max_turns: int = 12,
    ) -> CharacterContextResponse:
        bounded_turns = max(1, min(max_turns, settings.max_context_turns))
        state = await self._repo.get_or_create_character_state(player_id, character_id)
        turns = await self._repo.list_recent_turns(player_id, character_id, limit=bounded_turns)
        world_facts = await self._repo.list_world_facts(player_id)
        player_details = await self._repo.list_player_details(player_id)

        return CharacterContextResponse(
            player_id=player_id,
            character_id=character_id,
            character_state=CharacterMemoryStateResponse.model_validate(state),
            recent_turns=[DialogueTurnResponse.model_validate(t) for t in turns],
            world_facts=[WorldFactResponse.model_validate(w) for w in world_facts],
            player_details=[PlayerDetailResponse.model_validate(p) for p in player_details],
        )

    async def reset_character_history(
        self,
        player_id: str,
        character_id: str,
    ) -> MemoryResetResponse:
        deleted = await self._repo.reset_character_history(player_id, character_id)
        return MemoryResetResponse(
            player_id=player_id,
            character_id=character_id,
            deleted_turns=deleted,
        )
