from __future__ import annotations

from datetime import UTC, datetime

from sqlalchemy import delete, func, select
from sqlalchemy.ext.asyncio import AsyncSession

from app.models.memory import (
    CharacterMemoryState,
    DialogueTurnRecord,
    PlayerDetailRecord,
    WorldFactRecord,
)


class MemoryRepository:
    """Async data-access layer enforcing player_id isolation across all queries."""

    def __init__(self, db: AsyncSession) -> None:
        self._db = db

    async def get_turn_by_idempotency(
        self,
        player_id: str,
        idempotency_key: str,
    ) -> DialogueTurnRecord | None:
        stmt = select(DialogueTurnRecord).where(
            DialogueTurnRecord.player_id == player_id,
            DialogueTurnRecord.idempotency_key == idempotency_key,
        )
        return await self._db.scalar(stmt)

    async def get_or_create_character_state(
        self,
        player_id: str,
        character_id: str,
    ) -> CharacterMemoryState:
        stmt = select(CharacterMemoryState).where(
            CharacterMemoryState.player_id == player_id,
            CharacterMemoryState.character_id == character_id,
        )
        state = await self._db.scalar(stmt)
        if state is None:
            state = CharacterMemoryState(
                player_id=player_id,
                character_id=character_id,
                loyalty=50.0,
                suspicion=10.0,
                emotional_stance="Neutral",
                rolling_summary="",
            )
            self._db.add(state)
            await self._db.flush()
        return state

    async def insert_dialogue_turn(
        self,
        player_id: str,
        character_id: str,
        speaker: str,
        utterance: str,
        loyalty_delta: float,
        suspicion_delta: float,
        idempotency_key: str | None,
    ) -> DialogueTurnRecord:
        turn = DialogueTurnRecord(
            player_id=player_id,
            character_id=character_id,
            speaker=speaker,
            utterance=utterance,
            loyalty_delta=loyalty_delta,
            suspicion_delta=suspicion_delta,
            idempotency_key=idempotency_key,
        )
        self._db.add(turn)
        await self._db.flush()
        return turn

    async def count_turns_for_character(self, player_id: str, character_id: str) -> int:
        stmt = select(func.count(DialogueTurnRecord.id)).where(
            DialogueTurnRecord.player_id == player_id,
            DialogueTurnRecord.character_id == character_id,
        )
        result = await self._db.scalar(stmt)
        return int(result or 0)

    async def list_oldest_turns(
        self,
        player_id: str,
        character_id: str,
        limit: int,
    ) -> list[DialogueTurnRecord]:
        stmt = (
            select(DialogueTurnRecord)
            .where(
                DialogueTurnRecord.player_id == player_id,
                DialogueTurnRecord.character_id == character_id,
            )
            .order_by(DialogueTurnRecord.id.asc())
            .limit(limit)
        )
        rows = await self._db.scalars(stmt)
        return list(rows.all())

    async def delete_turns_by_ids(self, player_id: str, turn_ids: list[int]) -> None:
        if not turn_ids:
            return
        stmt = delete(DialogueTurnRecord).where(
            DialogueTurnRecord.player_id == player_id,
            DialogueTurnRecord.id.in_(turn_ids),
        )
        await self._db.execute(stmt)

    async def list_recent_turns(
        self,
        player_id: str,
        character_id: str,
        limit: int,
    ) -> list[DialogueTurnRecord]:
        stmt = (
            select(DialogueTurnRecord)
            .where(
                DialogueTurnRecord.player_id == player_id,
                DialogueTurnRecord.character_id == character_id,
            )
            .order_by(DialogueTurnRecord.id.desc())
            .limit(limit)
        )
        rows = list((await self._db.scalars(stmt)).all())
        rows.reverse()  # Chronological oldest -> newest for dialogue context replay
        return rows

    async def upsert_world_fact(
        self,
        player_id: str,
        fact_tag: str,
        statement: str,
        mutation_version: int,
        region: str,
    ) -> WorldFactRecord:
        stmt = select(WorldFactRecord).where(
            WorldFactRecord.player_id == player_id,
            WorldFactRecord.fact_tag == fact_tag,
        )
        existing = await self._db.scalar(stmt)
        if existing is None:
            record = WorldFactRecord(
                player_id=player_id,
                fact_tag=fact_tag,
                statement=statement,
                mutation_version=mutation_version,
                region=region,
                updated_at=datetime.now(UTC),
            )
            self._db.add(record)
            await self._db.flush()
            return record

        # Monotonic timeline guard: stale lower mutation_version never overwrites newer canon
        if mutation_version >= existing.mutation_version:
            existing.statement = statement
            existing.mutation_version = mutation_version
            existing.region = region
            existing.updated_at = datetime.now(UTC)
            await self._db.flush()
        return existing

    async def list_world_facts(self, player_id: str) -> list[WorldFactRecord]:
        stmt = (
            select(WorldFactRecord)
            .where(WorldFactRecord.player_id == player_id)
            .order_by(WorldFactRecord.updated_at.desc())
        )
        return list((await self._db.scalars(stmt)).all())

    async def upsert_player_detail(
        self,
        player_id: str,
        detail_key: str,
        detail_value: str,
        category: str,
    ) -> PlayerDetailRecord:
        stmt = select(PlayerDetailRecord).where(
            PlayerDetailRecord.player_id == player_id,
            PlayerDetailRecord.detail_key == detail_key,
        )
        existing = await self._db.scalar(stmt)
        if existing is None:
            record = PlayerDetailRecord(
                player_id=player_id,
                detail_key=detail_key,
                detail_value=detail_value,
                category=category,
                updated_at=datetime.now(UTC),
            )
            self._db.add(record)
            await self._db.flush()
            return record

        existing.detail_value = detail_value
        existing.category = category
        existing.updated_at = datetime.now(UTC)
        await self._db.flush()
        return existing

    async def list_player_details(self, player_id: str) -> list[PlayerDetailRecord]:
        stmt = (
            select(PlayerDetailRecord)
            .where(PlayerDetailRecord.player_id == player_id)
            .order_by(PlayerDetailRecord.detail_key.asc())
        )
        return list((await self._db.scalars(stmt)).all())

    async def reset_character_history(self, player_id: str, character_id: str) -> int:
        del_turns = delete(DialogueTurnRecord).where(
            DialogueTurnRecord.player_id == player_id,
            DialogueTurnRecord.character_id == character_id,
        )
        res = await self._db.execute(del_turns)
        del_state = delete(CharacterMemoryState).where(
            CharacterMemoryState.player_id == player_id,
            CharacterMemoryState.character_id == character_id,
        )
        await self._db.execute(del_state)
        await self._db.flush()
        return int(res.rowcount or 0)
