# Edrath Persistent Character & World Memory REST API

FastAPI + SQLAlchemy 2.0 Async microservice providing cross-session memory continuity for companions, NPCs, canon world facts, and shared player profile details.

## Quickstart (`uv`)

```powershell
cd Services\MemoryAPI
uv sync --extra dev
uv run uvicorn app.main:app --reload --host 127.0.0.1 --port 8000
```

## Endpoints (`/api/v1`)

| Method | Path | Purpose |
| :--- | :--- | :--- |
| `POST` | `/api/v1/memory/{player_id}/turns` | Record dialogue turn (supports `Idempotency-Key` header) & update loyalty/suspicion |
| `PUT` | `/api/v1/memory/{player_id}/world-facts` | Upsert established world truth guarded by monotonic `mutation_version` |
| `PUT` | `/api/v1/memory/{player_id}/player-details` | Persist explicit user/player preferences, identity choices, or vows |
| `GET` | `/api/v1/memory/{player_id}/context/{character_id}` | Fetch cross-session memory packet (relationship, rolling summary, recent turns, world canon, player details) |
| `DELETE` | `/api/v1/memory/{player_id}/characters/{character_id}` | Reset episodic turns & relationship state for a character |

## Run Tests & Linter

```powershell
uv run pytest -v
uv run ruff check app tests
```
