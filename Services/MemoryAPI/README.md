# Edrath Persistent Character, World & Bi-Temporal Memory REST API

FastAPI + SQLAlchemy 2.0 Async microservice powering cross-session memory continuity for *Edrath: The World That Forgot Tomorrow* — combining **Bi-Temporal Knowledge Graphs** (Valid Time + Transaction Time), **Hybrid BM25 + 128-dim Semantic Vector Reciprocal Rank Fusion (RRF)**, async background triple extraction, and **HMAC-SHA256 BOLA player isolation**.

## Architecture Highlight (Why Bi-Temporal KG + Hybrid RRF?)
- **Non-Destructive Timeline Memory:** Contradictions and world evolutions close old chapter intervals (`valid_to_chapter`) instead of overwriting facts, allowing exact *"What was true in Chapter 3?"* queries via `GET /query?as_of_chapter=3`.
- **Zero External LLM/Graph-DB Latency Spike:** Embedded `128-dim` `blake2b` vectors + BM25 RRF (`1/(60 + rank_vec) + 1/(60 + rank_lex)`) + `BackgroundTasks` extraction run in single-digit milliseconds locally on SQLite WAL and scale cleanly to PostgreSQL + `pgvector`.

## Quickstart (`uv`)

```powershell
cd Services\MemoryAPI
uv sync --extra dev
uv run uvicorn app.main:app --reload --host 127.0.0.1 --port 8000
```

## Container Quickstart (Rootless BuildKit)

```powershell
cd Services\MemoryAPI
docker compose up --build -d
```

## Endpoints (`/api/v1/memory`)

| Method | Path | Purpose |
| :--- | :--- | :--- |
| `POST` | `/{player_id}/turns` | Record dialogue turn (`Idempotency-Key` dedupe) & enqueue background graph extraction |
| `PUT` | `/{player_id}/world-facts` | Upsert established canon truth guarded by monotonic `mutation_version` |
| `PUT` | `/{player_id}/player-details` | Persist explicit player choices, promises, or identity traits |
| `PUT` | `/{player_id}/graph-facts` | Upsert a bi-temporal edge without destroying prior chapter history |
| `GET` | `/{player_id}/query` | Point-in-time (`as_of_chapter`, `timeline_state`) + Hybrid BM25/Vector RRF recall |
| `GET` | `/{player_id}/timeline-diff` | Audit `ADDED`, `CHANGED`, and `REMOVED` knowledge-graph truths between chapters |
| `GET` | `/{player_id}/turns` | Paginated chronological dialogue turns optionally filtered by `character_id` |
| `POST` | `/{player_id}/sync-snapshot` | Atomically sync save-game companion stances, world facts & temporal edges |
| `POST` | `/{player_id}/session-token` | Issue HMAC-SHA256 `X-Player-Token` scoped strictly to `{player_id}` |
| `GET` | `/{player_id}/context/{character_id}` | Fetch cross-session restoration packet (relationship, summary, turns, facts, graph edges) |
| `GET` | `/{player_id}/export` | Export portable campaign memory bundle (states, turns, facts, details, edges, telemetry count) |
| `GET` | `/{player_id}/summary` | Return save-slot record counts and wipe epoch without loading stored payloads |
| `POST` | `/{player_id}/import` | Atomically import/restore a portable campaign memory bundle (`replace_existing` supported) |
| `DELETE` | `/{player_id}/characters/{character_id}` | Reset episodic turns & relationship state for a character |
| `DELETE` | `/{player_id}` | Atomically wipe an entire save slot across all 6 tables & advance `PlayerSlotEpoch` to fence stale background tasks |

## Request Tracing & Rate Limiting

All `/api/` requests use an in-memory sliding-window limit keyed by client IP. The default is 600 requests per 60 seconds and both values are configurable through `EDRATH_MEMORY_RATE_LIMIT_REQUESTS_PER_MINUTE` and `EDRATH_MEMORY_RATE_LIMIT_WINDOW_SECONDS`. Throttled requests return an RFC 9457 `application/problem+json` response with HTTP `429` and a `Retry-After` header.

API responses include `X-Request-Id`. A supplied request ID is echoed; otherwise the service generates a UUID-based ID.

## Telemetry Endpoints (`/api/v1/telemetry`)

| Method | Path | Purpose |
| :--- | :--- | :--- |
| `POST` | `/{player_id}/batches` | Ingest a bounded batch of playtest telemetry events (`NarrativeChoice`, `MemoryMutation`, `ClockInstability`, `EndingReached`, `CrashBreadcrumb`) |
| `GET` | `/{player_id}/summary` | Return event counts by type, ending distributions & ranked Black Clock instability hotspots |

## Health & Observability Endpoints

| Method | Path | Purpose |
| :--- | :--- | :--- |
| `GET` | `/healthz` | Process liveness probe |
| `GET` | `/readyz` | Async DB readiness probe with active service `version` |
| `GET` | `/metrics` | Prometheus v0.0.4 RED counters, latency gauge & `embed_text_cached` hit/miss metrics |

## Run Tests & Linter

```powershell
uv run pytest -v
uv run ruff check app tests
```
