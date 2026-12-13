---
mode: agent
description: Scaffold a new BOLA-protected FastAPI MemoryAPI endpoint with strict Pydantic schemas, async repository query, and pytest coverage.
---
Add the requested endpoint in `Services/MemoryAPI/` following Clean Architecture:

1. Define strict Pydantic v2 request/response DTOs in `app/schemas/` (`extra="forbid"`, `str_strip_whitespace=True`, `strict=True`).
2. Implement the parameterized `player_id`-scoped SQLAlchemy 2.0 async method in `app/repositories/`.
3. Orchestrate domain mapping inside `app/services/`.
4. Expose the route in `app/api/v1/endpoints/` using `VerifiedPlayerId` (`get_verified_player_id`) and clear OpenAPI docstring.
5. Add happy-path, validation, and cross-tenant BOLA `403` async tests in `tests/test_memory_api.py`, update `Services/MemoryAPI/README.md`, and run `uv run ruff check app tests` plus `uv run pytest -v`.
