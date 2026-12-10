from __future__ import annotations

from datetime import UTC, datetime

from sqlalchemy.ext.asyncio import AsyncSession, async_sessionmaker

from app.core.config import settings
from app.repositories.memory_repo import MemoryRepository
from app.schemas.memory import (
    CampaignExportResponse,
    CampaignImportRequest,
    CampaignImportResponse,
    CharacterContextResponse,
    CharacterMemoryStateResponse,
    DialogueTurnCreateRequest,
    DialogueTurnListResponse,
    DialogueTurnResponse,
    HybridMemoryHitResponse,
    HybridMemoryQueryResponse,
    MemoryResetResponse,
    PlayerDetailResponse,
    PlayerDetailUpsertRequest,
    PlayerMemorySummaryResponse,
    PlayerWipeResponse,
    SaveSnapshotSyncRequest,
    SaveSnapshotSyncResponse,
    TemporalGraphEdgeResponse,
    TemporalGraphEdgeUpsertRequest,
    TemporalGraphEdgeUpsertResponse,
    TimelineDiffItem,
    TimelineDiffResponse,
    WorldFactResponse,
    WorldFactUpsertRequest,
)
from app.services.hybrid_rag import (
    RetrievalCandidate,
    decode_embedding,
    embed_text,
    embed_text_cached,
    encode_embedding,
    extract_temporal_triples,
    rank_with_hybrid_rrf,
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
        active_edges = await self._repo.list_temporal_edges(player_id, limit=25)

        return CharacterContextResponse(
            player_id=player_id,
            character_id=character_id,
            character_state=CharacterMemoryStateResponse.model_validate(state),
            recent_turns=[DialogueTurnResponse.model_validate(t) for t in turns],
            world_facts=[WorldFactResponse.model_validate(w) for w in world_facts],
            player_details=[PlayerDetailResponse.model_validate(p) for p in player_details],
            active_graph_edges=[
                TemporalGraphEdgeResponse.model_validate(edge) for edge in active_edges
            ],
        )

    async def upsert_temporal_edge(
        self,
        player_id: str,
        payload: TemporalGraphEdgeUpsertRequest,
    ) -> TemporalGraphEdgeUpsertResponse:
        searchable = (
            f"{payload.subject} {payload.predicate} {payload.object_value} {payload.fact_summary}"
        )
        embedding_json = encode_embedding(embed_text(searchable))
        active_edge, invalidated_id, superseded = await self._repo.upsert_temporal_edge(
            player_id=player_id,
            subject=payload.subject,
            predicate=payload.predicate,
            object_value=payload.object_value,
            fact_summary=payload.fact_summary,
            chapter=payload.chapter,
            timeline_state=payload.timeline_state,
            confidence=payload.confidence,
            embedding_json=embedding_json,
        )
        return TemporalGraphEdgeUpsertResponse(
            active_edge=TemporalGraphEdgeResponse.model_validate(active_edge),
            invalidated_edge_id=invalidated_id,
            superseded_previous_fact=superseded,
        )

    async def query_hybrid_memory(
        self,
        player_id: str,
        query: str,
        as_of_chapter: int | None = None,
        timeline_state: str | None = None,
        include_historical: bool = False,
        top_k: int = 8,
    ) -> HybridMemoryQueryResponse:
        edges = await self._repo.list_temporal_edges(
            player_id=player_id,
            as_of_chapter=as_of_chapter,
            timeline_state=timeline_state,
            include_historical=include_historical,
            limit=200,
        )
        candidates: list[RetrievalCandidate] = []
        for edge in edges:
            text_repr = (
                f"[{edge.timeline_state} Ch.{edge.valid_from_chapter}] "
                f"{edge.subject} {edge.predicate} {edge.object_value}: {edge.fact_summary}"
            )
            candidates.append(
                RetrievalCandidate(
                    source_type="graph_edge",
                    identifier=f"{edge.subject}.{edge.predicate}#{edge.id}",
                    content=text_repr,
                    embedding=decode_embedding(edge.embedding_json, text_repr),
                    chapter=edge.valid_from_chapter,
                    timeline_state=edge.timeline_state,
                    is_active=edge.valid_to_chapter is None and edge.invalidated_at is None,
                )
            )

        # Point-in-time historical reconstruction strictly prevents future canon leakage
        if as_of_chapter is None:
            for fact in await self._repo.list_world_facts(player_id):
                text_repr = f"[WorldFact:{fact.region} v{fact.mutation_version}] {fact.statement}"
                candidates.append(
                    RetrievalCandidate(
                        source_type="world_fact",
                        identifier=fact.fact_tag,
                        content=text_repr,
                        embedding=embed_text_cached(text_repr),
                        chapter=None,
                        timeline_state="PresentTimeline",
                        is_active=True,
                    )
                )
            for detail in await self._repo.list_player_details(player_id):
                text_repr = (
                    f"[PlayerDetail:{detail.category}] {detail.detail_key}: {detail.detail_value}"
                )
                candidates.append(
                    RetrievalCandidate(
                        source_type="player_detail",
                        identifier=detail.detail_key,
                        content=text_repr,
                        embedding=embed_text_cached(text_repr),
                        chapter=None,
                        timeline_state="PresentTimeline",
                        is_active=True,
                    )
                )
            for turn in await self._repo.list_recent_player_turns(player_id, limit=80):
                text_repr = f"[{turn.character_id}] {turn.speaker}: {turn.utterance}"
                candidates.append(
                    RetrievalCandidate(
                        source_type="dialogue_turn",
                        identifier=f"turn:{turn.character_id}:{turn.id}",
                        content=text_repr,
                        embedding=embed_text_cached(text_repr),
                        chapter=None,
                        timeline_state="PresentTimeline",
                        is_active=True,
                    )
                )

        ranked_hits = rank_with_hybrid_rrf(query=query, candidates=candidates, top_k=top_k)
        return HybridMemoryQueryResponse(
            player_id=player_id,
            query=query,
            as_of_chapter=as_of_chapter,
            timeline_state=timeline_state,
            total_candidates_evaluated=len(candidates),
            hits=[
                HybridMemoryHitResponse(
                    source_type=h.source_type,
                    identifier=h.identifier,
                    content=h.content,
                    rrf_score=h.rrf_score,
                    vector_score=h.vector_score,
                    lexical_score=h.lexical_score,
                    chapter=h.chapter,
                    timeline_state=h.timeline_state,
                    is_active=h.is_active,
                )
                for h in ranked_hits
            ],
        )

    async def sync_save_snapshot(
        self,
        player_id: str,
        payload: SaveSnapshotSyncRequest,
    ) -> SaveSnapshotSyncResponse:
        now = datetime.now(UTC)
        for companion in payload.companions:
            state = await self._repo.get_or_create_character_state(
                player_id,
                companion.character_id,
            )
            state.loyalty = companion.loyalty
            state.suspicion = companion.suspicion
            state.emotional_stance = companion.emotional_stance
            state.updated_at = now

        for fact in payload.world_facts:
            await self.upsert_world_fact(player_id, fact)

        superseded_count = 0
        for edge in payload.graph_edges:
            res = await self.upsert_temporal_edge(player_id, edge)
            if res.superseded_previous_fact:
                superseded_count += 1

        await self._repo.upsert_player_detail(
            player_id=player_id,
            detail_key="campaign_checkpoint",
            detail_value=(
                f"chapter={payload.chapter}, day={payload.settlement_day}, "
                f"loop_broken={payload.loop_broken}, pruned={payload.pruned_futures_count}"
            ),
            category="SaveProgress",
        )

        return SaveSnapshotSyncResponse(
            player_id=player_id,
            synced_companions=len(payload.companions),
            synced_world_facts=len(payload.world_facts),
            synced_graph_edges=len(payload.graph_edges),
            superseded_edges=superseded_count,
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

    async def export_campaign_state(
        self,
        player_id: str,
        include_historical: bool = True,
        max_turns: int = 500,
    ) -> CampaignExportResponse:
        states = await self._repo.list_character_states(player_id)
        turns = await self._repo.list_all_player_turns(player_id, limit=max_turns)
        facts = await self._repo.list_world_facts(player_id)
        details = await self._repo.list_player_details(player_id)
        edges = await self._repo.list_temporal_edges(
            player_id=player_id,
            include_historical=include_historical,
            limit=500,
        )
        telemetry_count = await self._repo.count_player_telemetry_events(player_id)

        return CampaignExportResponse(
            player_id=player_id,
            exported_at=datetime.now(UTC),
            character_states=[CharacterMemoryStateResponse.model_validate(s) for s in states],
            dialogue_turns=[DialogueTurnResponse.model_validate(t) for t in turns],
            world_facts=[WorldFactResponse.model_validate(f) for f in facts],
            player_details=[PlayerDetailResponse.model_validate(d) for d in details],
            temporal_graph_edges=[TemporalGraphEdgeResponse.model_validate(e) for e in edges],
            telemetry_events_count=telemetry_count,
        )

    async def wipe_player_slot(self, player_id: str) -> PlayerWipeResponse:
        counts = await self._repo.wipe_player_slot(player_id)
        return PlayerWipeResponse(
            player_id=player_id,
            **counts,
        )

    async def import_campaign_state(
        self,
        player_id: str,
        payload: CampaignImportRequest,
    ) -> CampaignImportResponse:
        if payload.replace_existing:
            await self._repo.wipe_player_slot(player_id)

        now = datetime.now(UTC)
        for char_state in payload.character_states:
            state = await self._repo.get_or_create_character_state(
                player_id, char_state.character_id
            )
            state.loyalty = char_state.loyalty
            state.suspicion = char_state.suspicion
            state.emotional_stance = char_state.emotional_stance
            state.rolling_summary = char_state.rolling_summary
            state.updated_at = now

        for turn in payload.dialogue_turns:
            await self._repo.get_or_create_character_state(player_id, turn.character_id)
            await self._repo.insert_dialogue_turn(
                player_id=player_id,
                character_id=turn.character_id,
                speaker=turn.speaker,
                utterance=turn.utterance,
                loyalty_delta=turn.loyalty_delta,
                suspicion_delta=turn.suspicion_delta,
                idempotency_key=None,
            )

        for fact in payload.world_facts:
            await self.upsert_world_fact(player_id, fact)

        for detail in payload.player_details:
            await self._repo.upsert_player_detail(
                player_id=player_id,
                detail_key=detail.detail_key,
                detail_value=detail.detail_value,
                category=detail.category,
            )

        sorted_edges = sorted(
            payload.temporal_graph_edges,
            key=lambda item: item.valid_from_chapter,
        )
        for edge in sorted_edges:
            if edge.valid_to_chapter is not None:
                text_repr = (
                    f"{edge.subject} {edge.predicate} {edge.object_value}: {edge.fact_summary}"
                )
                emb_json = encode_embedding(embed_text(text_repr))
                await self._repo.insert_historical_temporal_edge(
                    player_id=player_id,
                    subject=edge.subject,
                    predicate=edge.predicate,
                    object_value=edge.object_value,
                    fact_summary=edge.fact_summary,
                    valid_from_chapter=edge.valid_from_chapter,
                    valid_to_chapter=edge.valid_to_chapter,
                    timeline_state=edge.timeline_state,
                    confidence=edge.confidence,
                    embedding_json=emb_json,
                )
            else:
                await self.upsert_temporal_edge(
                    player_id=player_id,
                    payload=TemporalGraphEdgeUpsertRequest(
                        subject=edge.subject,
                        predicate=edge.predicate,
                        object_value=edge.object_value,
                        fact_summary=edge.fact_summary,
                        chapter=edge.valid_from_chapter,
                        timeline_state=edge.timeline_state,
                        confidence=edge.confidence,
                    ),
                )

        return CampaignImportResponse(
            player_id=player_id,
            replaced_existing=payload.replace_existing,
            imported_character_states=len(payload.character_states),
            imported_dialogue_turns=len(payload.dialogue_turns),
            imported_world_facts=len(payload.world_facts),
            imported_player_details=len(payload.player_details),
            imported_temporal_edges=len(payload.temporal_graph_edges),
        )

    async def get_player_memory_summary(self, player_id: str) -> PlayerMemorySummaryResponse:
        counts = await self._repo.summarize_player_slot(player_id)
        return PlayerMemorySummaryResponse(
            player_id=player_id,
            **counts,
        )

    async def list_paginated_turns(
        self,
        player_id: str,
        character_id: str | None = None,
        offset: int = 0,
        limit: int = 25,
    ) -> DialogueTurnListResponse:
        total_count, rows = await self._repo.list_turns_paginated(
            player_id=player_id,
            character_id=character_id,
            offset=offset,
            limit=limit,
        )
        return DialogueTurnListResponse(
            player_id=player_id,
            character_id=character_id,
            total_count=total_count,
            offset=offset,
            limit=limit,
            items=[DialogueTurnResponse.model_validate(item) for item in rows],
        )

    async def compute_timeline_diff(
        self,
        player_id: str,
        from_chapter: int,
        to_chapter: int,
        timeline_state: str | None = None,
    ) -> TimelineDiffResponse:
        before_edges = await self._repo.list_temporal_edges(
            player_id=player_id,
            as_of_chapter=from_chapter,
            timeline_state=timeline_state,
            limit=500,
        )
        after_edges = await self._repo.list_temporal_edges(
            player_id=player_id,
            as_of_chapter=to_chapter,
            timeline_state=timeline_state,
            limit=500,
        )

        before_map = {(e.subject, e.predicate, e.timeline_state): e for e in before_edges}
        after_map = {(e.subject, e.predicate, e.timeline_state): e for e in after_edges}
        all_keys = sorted(set(before_map) | set(after_map))

        items: list[TimelineDiffItem] = []
        added_count = 0
        changed_count = 0
        removed_count = 0

        for key in all_keys:
            subj, pred, t_state = key
            b_edge = before_map.get(key)
            a_edge = after_map.get(key)
            if b_edge is None and a_edge is not None:
                added_count += 1
                items.append(
                    TimelineDiffItem(
                        subject=subj,
                        predicate=pred,
                        timeline_state=t_state,
                        change_type="ADDED",
                        after_object=a_edge.object_value,
                        after_summary=a_edge.fact_summary,
                    )
                )
            elif b_edge is not None and a_edge is None:
                removed_count += 1
                items.append(
                    TimelineDiffItem(
                        subject=subj,
                        predicate=pred,
                        timeline_state=t_state,
                        change_type="REMOVED",
                        before_object=b_edge.object_value,
                        before_summary=b_edge.fact_summary,
                    )
                )
            elif b_edge is not None and a_edge is not None and (
                b_edge.object_value != a_edge.object_value
                or b_edge.fact_summary != a_edge.fact_summary
            ):
                changed_count += 1
                items.append(
                    TimelineDiffItem(
                        subject=subj,
                        predicate=pred,
                        timeline_state=t_state,
                        change_type="CHANGED",
                        before_object=b_edge.object_value,
                        after_object=a_edge.object_value,
                        before_summary=b_edge.fact_summary,
                        after_summary=a_edge.fact_summary,
                    )
                )

        return TimelineDiffResponse(
            player_id=player_id,
            from_chapter=from_chapter,
            to_chapter=to_chapter,
            total_changes=len(items),
            added_count=added_count,
            changed_count=changed_count,
            removed_count=removed_count,
            items=items,
        )


async def run_background_turn_extraction(
    session_factory: async_sessionmaker[AsyncSession],
    player_id: str,
    character_id: str,
    speaker: str,
    utterance: str,
    chapter: int,
    timeline_state: str,
    expected_wipe_epoch: int | None = None,
) -> None:
    """Asynchronously extracts temporal narrative triples after POST /turns returns HTTP 201."""
    triples = extract_temporal_triples(
        utterance=utterance,
        speaker=speaker,
        character_id=character_id,
    )
    if not triples:
        return

    async with session_factory() as session:
        repo = MemoryRepository(session)
        # Abort cleanly if DELETE /{player_id} wiped the slot while this background job was queued
        if expected_wipe_epoch is not None:
            current_epoch = await repo.get_wipe_epoch(player_id)
            if current_epoch != expected_wipe_epoch:
                return
        service = MemoryService(repo)
        for triple in triples:
            await service.upsert_temporal_edge(
                player_id=player_id,
                payload=TemporalGraphEdgeUpsertRequest(
                    subject=triple.subject,
                    predicate=triple.predicate,
                    object_value=triple.object_value,
                    fact_summary=triple.fact_summary,
                    chapter=chapter,
                    timeline_state=timeline_state,
                    confidence=triple.confidence,
                ),
            )
        await session.commit()
