from __future__ import annotations

from datetime import UTC, datetime

from sqlalchemy import delete, func, or_, select
from sqlalchemy.ext.asyncio import AsyncSession

from app.models.memory import (
    CharacterMemoryState,
    DialogueTurnRecord,
    PlayerDetailRecord,
    PlayerSlotEpoch,
    TemporalMemoryEdge,
    WorldFactRecord,
)
from app.models.telemetry import TelemetryEventRecord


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

    async def list_recent_player_turns(
        self,
        player_id: str,
        limit: int = 100,
    ) -> list[DialogueTurnRecord]:
        stmt = (
            select(DialogueTurnRecord)
            .where(DialogueTurnRecord.player_id == player_id)
            .order_by(DialogueTurnRecord.id.desc())
            .limit(limit)
        )
        return list((await self._db.scalars(stmt)).all())

    async def upsert_temporal_edge(
        self,
        player_id: str,
        subject: str,
        predicate: str,
        object_value: str,
        fact_summary: str,
        chapter: int,
        timeline_state: str,
        confidence: float,
        embedding_json: str,
    ) -> tuple[TemporalMemoryEdge, int | None, bool]:
        """Inserts a bi-temporal edge and non-destructively closes any superseded truth."""
        now = datetime.now(UTC)
        active_stmt = (
            select(TemporalMemoryEdge)
            .where(
                TemporalMemoryEdge.player_id == player_id,
                TemporalMemoryEdge.subject == subject,
                TemporalMemoryEdge.predicate == predicate,
                TemporalMemoryEdge.timeline_state == timeline_state,
                TemporalMemoryEdge.valid_to_chapter.is_(None),
                TemporalMemoryEdge.invalidated_at.is_(None),
            )
            .order_by(TemporalMemoryEdge.valid_from_chapter.desc(), TemporalMemoryEdge.id.desc())
        )
        existing_active = await self._db.scalar(active_stmt)
        invalidated_id: int | None = None
        superseded = False
        valid_to_chapter: int | None = None

        if existing_active is not None:
            if (
                existing_active.object_value == object_value
                and existing_active.fact_summary == fact_summary
                and existing_active.valid_from_chapter <= chapter
            ):
                existing_active.confidence = confidence
                existing_active.tx_recorded_at = now
                await self._db.flush()
                return existing_active, None, False

            if chapter >= existing_active.valid_from_chapter:
                existing_active.valid_to_chapter = chapter
                existing_active.invalidated_at = now
                invalidated_id = existing_active.id
                superseded = True
            else:
                # Out-of-order historical backfill terminates cleanly where future truth began
                valid_to_chapter = existing_active.valid_from_chapter

        new_edge = TemporalMemoryEdge(
            player_id=player_id,
            subject=subject,
            predicate=predicate,
            object_value=object_value,
            fact_summary=fact_summary,
            timeline_state=timeline_state,
            valid_from_chapter=chapter,
            valid_to_chapter=valid_to_chapter,
            valid_at=now,
            invalidated_at=None,
            tx_recorded_at=now,
            confidence=confidence,
            embedding_json=embedding_json,
        )
        self._db.add(new_edge)
        await self._db.flush()
        return new_edge, invalidated_id, superseded

    async def list_temporal_edges(
        self,
        player_id: str,
        as_of_chapter: int | None = None,
        timeline_state: str | None = None,
        include_historical: bool = False,
        limit: int = 200,
    ) -> list[TemporalMemoryEdge]:
        stmt = select(TemporalMemoryEdge).where(TemporalMemoryEdge.player_id == player_id)
        if timeline_state is not None:
            stmt = stmt.where(TemporalMemoryEdge.timeline_state == timeline_state)

        if as_of_chapter is not None:
            stmt = stmt.where(
                TemporalMemoryEdge.valid_from_chapter <= as_of_chapter,
                or_(
                    TemporalMemoryEdge.valid_to_chapter.is_(None),
                    TemporalMemoryEdge.valid_to_chapter > as_of_chapter,
                ),
            )
        elif not include_historical:
            stmt = stmt.where(
                TemporalMemoryEdge.valid_to_chapter.is_(None),
                TemporalMemoryEdge.invalidated_at.is_(None),
            )

        stmt = stmt.order_by(
            TemporalMemoryEdge.valid_from_chapter.desc(),
            TemporalMemoryEdge.id.desc(),
        ).limit(limit)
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

    async def list_character_states(self, player_id: str) -> list[CharacterMemoryState]:
        stmt = (
            select(CharacterMemoryState)
            .where(CharacterMemoryState.player_id == player_id)
            .order_by(CharacterMemoryState.character_id.asc())
        )
        return list((await self._db.scalars(stmt)).all())

    async def list_all_player_turns(
        self,
        player_id: str,
        limit: int = 500,
    ) -> list[DialogueTurnRecord]:
        stmt = (
            select(DialogueTurnRecord)
            .where(DialogueTurnRecord.player_id == player_id)
            .order_by(DialogueTurnRecord.id.asc())
            .limit(limit)
        )
        return list((await self._db.scalars(stmt)).all())

    async def count_player_telemetry_events(self, player_id: str) -> int:
        stmt = (
            select(func.count())
            .select_from(TelemetryEventRecord)
            .where(TelemetryEventRecord.player_id == player_id)
        )
        return int(await self._db.scalar(stmt) or 0)

    async def wipe_player_slot(self, player_id: str) -> dict[str, int]:
        delete_statements = (
            (
                "deleted_dialogue_turns",
                delete(DialogueTurnRecord).where(DialogueTurnRecord.player_id == player_id),
            ),
            (
                "deleted_character_states",
                delete(CharacterMemoryState).where(CharacterMemoryState.player_id == player_id),
            ),
            (
                "deleted_world_facts",
                delete(WorldFactRecord).where(WorldFactRecord.player_id == player_id),
            ),
            (
                "deleted_player_details",
                delete(PlayerDetailRecord).where(PlayerDetailRecord.player_id == player_id),
            ),
            (
                "deleted_temporal_edges",
                delete(TemporalMemoryEdge).where(TemporalMemoryEdge.player_id == player_id),
            ),
            (
                "deleted_telemetry_events",
                delete(TelemetryEventRecord).where(TelemetryEventRecord.player_id == player_id),
            ),
        )
        counts: dict[str, int] = {}
        for field_name, stmt in delete_statements:
            result = await self._db.execute(stmt)
            counts[field_name] = int(result.rowcount or 0)
        await self.bump_wipe_epoch(player_id)
        await self._db.flush()
        return counts

    async def get_wipe_epoch(self, player_id: str) -> int:
        stmt = select(PlayerSlotEpoch.wipe_epoch).where(PlayerSlotEpoch.player_id == player_id)
        val = await self._db.scalar(stmt)
        return int(val or 0)

    async def bump_wipe_epoch(self, player_id: str) -> int:
        now = datetime.now(UTC)
        stmt = select(PlayerSlotEpoch).where(PlayerSlotEpoch.player_id == player_id)
        record = await self._db.scalar(stmt)
        if record is None:
            record = PlayerSlotEpoch(player_id=player_id, wipe_epoch=1, updated_at=now)
            self._db.add(record)
        else:
            record.wipe_epoch += 1
            record.updated_at = now
        await self._db.flush()
        return record.wipe_epoch

    async def insert_historical_temporal_edge(
        self,
        player_id: str,
        subject: str,
        predicate: str,
        object_value: str,
        fact_summary: str,
        valid_from_chapter: int,
        valid_to_chapter: int,
        timeline_state: str,
        confidence: float,
        embedding_json: str,
    ) -> TemporalMemoryEdge:
        now = datetime.now(UTC)
        edge = TemporalMemoryEdge(
            player_id=player_id,
            subject=subject,
            predicate=predicate,
            object_value=object_value,
            fact_summary=fact_summary,
            timeline_state=timeline_state,
            valid_from_chapter=valid_from_chapter,
            valid_to_chapter=valid_to_chapter,
            valid_at=now,
            invalidated_at=now,
            tx_recorded_at=now,
            confidence=confidence,
            embedding_json=embedding_json,
        )
        self._db.add(edge)
        await self._db.flush()
        return edge

    async def summarize_player_slot(self, player_id: str) -> dict[str, int]:
        count_queries = (
            (
                "character_states_count",
                select(func.count())
                .select_from(CharacterMemoryState)
                .where(CharacterMemoryState.player_id == player_id),
            ),
            (
                "dialogue_turns_count",
                select(func.count())
                .select_from(DialogueTurnRecord)
                .where(DialogueTurnRecord.player_id == player_id),
            ),
            (
                "world_facts_count",
                select(func.count())
                .select_from(WorldFactRecord)
                .where(WorldFactRecord.player_id == player_id),
            ),
            (
                "player_details_count",
                select(func.count())
                .select_from(PlayerDetailRecord)
                .where(PlayerDetailRecord.player_id == player_id),
            ),
            (
                "active_graph_edges_count",
                select(func.count())
                .select_from(TemporalMemoryEdge)
                .where(
                    TemporalMemoryEdge.player_id == player_id,
                    TemporalMemoryEdge.valid_to_chapter.is_(None),
                    TemporalMemoryEdge.invalidated_at.is_(None),
                ),
            ),
            (
                "historical_graph_edges_count",
                select(func.count())
                .select_from(TemporalMemoryEdge)
                .where(
                    TemporalMemoryEdge.player_id == player_id,
                    or_(
                        TemporalMemoryEdge.valid_to_chapter.is_not(None),
                        TemporalMemoryEdge.invalidated_at.is_not(None),
                    ),
                ),
            ),
        )
        summary: dict[str, int] = {}
        for field_name, stmt in count_queries:
            summary[field_name] = int(await self._db.scalar(stmt) or 0)
        summary["telemetry_events_count"] = await self.count_player_telemetry_events(player_id)
        summary["wipe_epoch"] = await self.get_wipe_epoch(player_id)
        return summary

    async def list_turns_paginated(
        self,
        player_id: str,
        character_id: str | None = None,
        offset: int = 0,
        limit: int = 25,
    ) -> tuple[int, list[DialogueTurnRecord]]:
        count_stmt = (
            select(func.count())
            .select_from(DialogueTurnRecord)
            .where(DialogueTurnRecord.player_id == player_id)
        )
        rows_stmt = select(DialogueTurnRecord).where(DialogueTurnRecord.player_id == player_id)
        if character_id is not None:
            count_stmt = count_stmt.where(DialogueTurnRecord.character_id == character_id)
            rows_stmt = rows_stmt.where(DialogueTurnRecord.character_id == character_id)

        total_count = int(await self._db.scalar(count_stmt) or 0)
        paged_stmt = (
            rows_stmt.order_by(DialogueTurnRecord.id.asc()).offset(offset).limit(limit)
        )
        items = list((await self._db.scalars(paged_stmt)).all())
        return total_count, items
