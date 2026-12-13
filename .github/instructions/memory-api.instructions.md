---
applyTo: "Services/MemoryAPI/**/*.py"
---
# FastAPI Persistent Memory Service Guidelines (`Services/MemoryAPI`)

1. **Layered Clean Architecture:**
   - `app/api/v1/endpoints/`: HTTP routing, `VerifiedPlayerId` injection, query/header validation, and status codes only.
   - `app/services/`: Domain logic (compaction, bi-temporal diffs, RRF ranking, snapshot sync). Never leak SQLAlchemy ORM models out of services.
   - `app/repositories/`: Parameterized SQLAlchemy 2.0 async queries scoped strictly by `player_id`.
2. **Strict Contracts & Security (OWASP API Top 10):**
   - Incoming request schemas MUST configure `model_config = ConfigDict(extra="forbid", str_strip_whitespace=True, strict=True)`.
   - All player-scoped routes MUST depend on `VerifiedPlayerId` (`get_verified_player_id`) to validate identifier regex (`^[A-Za-z0-9_.-]{2,64}$`) and HMAC-SHA256 `X-Player-Token`.
   - Background tasks spawned after `POST /turns` MUST capture and verify `PlayerSlotEpoch` (`expected_wipe_epoch`) before writing `TemporalMemoryEdge` rows.
   - Never expose raw stack traces or SQL details; return RFC 9457 `application/problem+json` via `ProblemDetail`.
3. **Performance & Linting:**
   - Keep heavy retrieval (`embed_text_cached`) bounded via `lru_cache` and push aggregations down to SQL (`func.count`, `GROUP BY`).
   - Satisfy all Ruff rules (`E, F, B, ASYNC, S, UP, PERF, SIM, I`, line length `<= 100`) and full typing with zero `Any` leaks in public signatures.
   - Add deterministic async tests in `tests/` using `api_client` fixtures and clean up any global state (`rate_limiter.reset()`) in `finally` blocks.
