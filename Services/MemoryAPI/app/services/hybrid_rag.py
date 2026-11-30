from __future__ import annotations

import hashlib
import json
import math
import re
from collections import Counter
from dataclasses import dataclass
from functools import lru_cache

EMBEDDING_DIM = 128
RRF_K = 60

_TOKEN_RE = re.compile(r"[a-z0-9]{2,}")

# Lightweight heuristic narrative triggers for background graph extraction (zero LLM latency)
_EXTRACTION_RULES: tuple[tuple[str, re.Pattern[str]], ...] = (
    ("SWORN_PACT", re.compile(r"\b(?:swear|swore|promise|promised|vow|vowed|pact)\b", re.I)),
    ("BETRAYAL_EVENT", re.compile(r"\b(?:betray|betrayed|deceived|lied|framed|ambush)\b", re.I)),
    ("FACTION_ALLY", re.compile(r"\b(?:ally|allied|trust|protect|spared|rescued)\b", re.I)),
    (
        "TIMELINE_SECRET",
        re.compile(r"\b(?:loop|erased|timeline|secret|crypt|notch|murdered)\b", re.I),
    ),
)


@dataclass(frozen=True, slots=True)
class ExtractedTriple:
    """Structured narrative relation asynchronously derived from a dialogue turn."""

    subject: str
    predicate: str
    object_value: str
    fact_summary: str
    confidence: float


@dataclass(frozen=True, slots=True)
class RetrievalCandidate:
    """Unified searchable memory item from graph edges, world facts, player details, or turns."""

    source_type: str
    identifier: str
    content: str
    embedding: tuple[float, ...]
    chapter: int | None
    timeline_state: str | None
    is_active: bool


@dataclass(frozen=True, slots=True)
class RankedMemoryHit:
    """Scored candidate ranked via Reciprocal Rank Fusion over vector + BM25 lexical ranks."""

    source_type: str
    identifier: str
    content: str
    rrf_score: float
    vector_score: float
    lexical_score: float
    chapter: int | None
    timeline_state: str | None
    is_active: bool


def tokenize_for_retrieval(text: str) -> list[str]:
    """Extracts normalized lowercase word tokens plus morphological prefixes/char 3-grams."""
    words = _TOKEN_RE.findall(text.lower())
    features: list[str] = list(words)
    if len(words) > 1:
        features.extend(f"{words[idx]}_{words[idx + 1]}" for idx in range(len(words) - 1))
    for word in words:
        if len(word) >= 4:
            features.extend(f"#{word[i : i + 3]}" for i in range(len(word) - 2))
    return features


@lru_cache(maxsize=2048)
def embed_text_cached(text: str) -> tuple[float, ...]:
    """Computes and caches deterministic 128-dim L2-normalized semantic vector."""
    vector = [0.0] * EMBEDDING_DIM
    tokens = tokenize_for_retrieval(text)
    if not tokens:
        return tuple(vector)

    for token in tokens:
        digest = hashlib.blake2b(token.encode("utf-8"), digest_size=8).digest()
        val = int.from_bytes(digest, "little")
        bucket = val % EMBEDDING_DIM
        sign = 1.0 if ((val >> 8) & 1) == 0 else -1.0
        # Exact whole-word hits carry higher weight than subword character trigrams
        weight = 1.0 if not token.startswith("#") else 0.35
        vector[bucket] += sign * weight

    norm = math.sqrt(sum(v * v for v in vector))
    if norm <= 1e-12:
        return tuple(vector)
    return tuple(round(v / norm, 6) for v in vector)


def embed_text(text: str) -> list[float]:
    """Returns mutable list representation of deterministic 128-dim L2-normalized vector."""
    return list(embed_text_cached(text))


def encode_embedding(vector: list[float]) -> str:
    """Serializes vector cleanly into compact JSON text for portable SQL storage."""
    return json.dumps(vector, separators=(",", ":"))


def decode_embedding(payload: str, fallback_text: str) -> tuple[float, ...]:
    """Deserializes stored embedding vector with LRU-cached fallback computation."""
    if payload:
        try:
            loaded = json.loads(payload)
            if isinstance(loaded, list) and len(loaded) == EMBEDDING_DIM:
                return tuple(float(x) for x in loaded)
        except (ValueError, TypeError):
            pass
    return embed_text_cached(fallback_text)


def cosine_similarity(vec_a: tuple[float, ...], vec_b: tuple[float, ...]) -> float:
    """Computes cosine similarity assuming bounded L2-normalized vectors."""
    if len(vec_a) != len(vec_b) or not vec_a:
        return 0.0
    dot = sum(a * b for a, b in zip(vec_a, vec_b, strict=True))
    return max(0.0, min(1.0, dot))


def rank_with_hybrid_rrf(
    query: str,
    candidates: list[RetrievalCandidate],
    top_k: int = 8,
    w_vec: float = 0.55,
    w_lex: float = 0.45,
) -> list[RankedMemoryHit]:
    """Scores and ranks candidates via Reciprocal Rank Fusion (BM25 lexical + cosine vector)."""
    if not candidates:
        return []

    query_vec = embed_text_cached(query)
    query_words = _TOKEN_RE.findall(query.lower())
    unique_query_words = tuple(dict.fromkeys(query_words))

    doc_counters: list[Counter[str]] = []
    doc_lengths: list[int] = []
    total_len = 0
    for cand in candidates:
        words = _TOKEN_RE.findall(cand.content.lower())
        doc_len = max(1, len(words))
        total_len += doc_len
        doc_lengths.append(doc_len)
        doc_counters.append(Counter(words))

    doc_count = len(candidates)
    avg_len = max(1.0, total_len / doc_count)

    # Precompute BM25 IDF weights once per unique query term across corpus
    idf_map: dict[str, float] = {}
    for q_word in unique_query_words:
        term_df = sum(1 for counts in doc_counters if q_word in counts)
        idf_map[q_word] = math.log(1.0 + (doc_count - term_df + 0.5) / (term_df + 0.5))

    raw_scores: list[tuple[int, float, float]] = []
    k1 = 1.5
    b = 0.75

    for idx, candidate in enumerate(candidates):
        vec_sim = cosine_similarity(query_vec, candidate.embedding)
        counts = doc_counters[idx]
        doc_len = doc_lengths[idx]
        len_norm = 1.0 - b + b * (doc_len / avg_len)

        bm25 = 0.0
        for q_word in query_words:
            tf = counts.get(q_word, 0)
            if tf > 0:
                bm25 += idf_map[q_word] * (tf * (k1 + 1.0)) / (tf + k1 * len_norm)

        raw_scores.append((idx, vec_sim, bm25))

    vec_ranked = sorted(
        (item for item in raw_scores if item[1] > 0.05),
        key=lambda item: item[1],
        reverse=True,
    )
    lex_ranked = sorted(
        (item for item in raw_scores if item[2] > 0.0),
        key=lambda item: item[2],
        reverse=True,
    )

    vec_rank_map = {item[0]: rank + 1 for rank, item in enumerate(vec_ranked)}
    lex_rank_map = {item[0]: rank + 1 for rank, item in enumerate(lex_ranked)}

    fused_hits: list[RankedMemoryHit] = []
    for idx, vec_sim, bm25 in raw_scores:
        rank_v = vec_rank_map.get(idx)
        rank_l = lex_rank_map.get(idx)
        if rank_v is None and rank_l is None:
            continue

        rrf = 0.0
        if rank_v is not None:
            rrf += w_vec / (RRF_K + rank_v)
        if rank_l is not None:
            rrf += w_lex / (RRF_K + rank_l)

        cand = candidates[idx]
        fused_hits.append(
            RankedMemoryHit(
                source_type=cand.source_type,
                identifier=cand.identifier,
                content=cand.content,
                rrf_score=round(rrf, 6),
                vector_score=round(vec_sim, 4),
                lexical_score=round(bm25, 4),
                chapter=cand.chapter,
                timeline_state=cand.timeline_state,
                is_active=cand.is_active,
            )
        )

    fused_hits.sort(
        key=lambda h: (h.rrf_score, h.lexical_score, h.vector_score),
        reverse=True,
    )
    return fused_hits[:top_k]


def extract_temporal_triples(
    utterance: str,
    speaker: str,
    character_id: str,
) -> list[ExtractedTriple]:
    """Derives structured temporal graph edges asynchronously from salient dialogue turns."""
    extracted: list[ExtractedTriple] = []
    snippet = utterance.strip()[:220]
    if not snippet:
        return extracted

    for predicate, pattern in _EXTRACTION_RULES:
        if pattern.search(snippet):
            extracted.append(
                ExtractedTriple(
                    subject=speaker,
                    predicate=predicate,
                    object_value=f"{character_id}:{snippet[:96]}",
                    fact_summary=f"{speaker} -> {character_id} ({predicate}): {snippet}",
                    confidence=0.85,
                )
            )
    return extracted
