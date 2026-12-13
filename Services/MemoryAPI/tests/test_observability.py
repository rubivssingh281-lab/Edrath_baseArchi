from __future__ import annotations

from collections.abc import AsyncGenerator
from pathlib import Path

import pytest
from httpx import ASGITransport, AsyncClient
from sqlalchemy.ext.asyncio import AsyncSession, async_sessionmaker

from app.core.config import settings
from app.core.database import Base, build_async_engine, get_db
from app.main import app


@pytest.fixture()
async def obs_client(tmp_path: Path) -> AsyncGenerator[AsyncClient, None]:
    db_path = tmp_path / "test_edrath_obs.db"
    test_engine = build_async_engine(f"sqlite+aiosqlite:///{db_path}")
    async with test_engine.begin() as conn:
        await conn.run_sync(Base.metadata.create_all)

    session_factory = async_sessionmaker(test_engine, expire_on_commit=False)

    async def _override_get_db() -> AsyncGenerator[AsyncSession, None]:
        async with session_factory() as session:
            try:
                yield session
                await session.commit()
            except Exception:
                await session.rollback()
                raise

    app.dependency_overrides[get_db] = _override_get_db
    async with AsyncClient(
        transport=ASGITransport(app=app),
        base_url="http://testserver",
        headers={"X-API-Key": settings.api_token},
    ) as client:
        yield client

    app.dependency_overrides.clear()
    await test_engine.dispose()


async def test_prometheus_metrics_and_readiness_version(obs_client: AsyncClient) -> None:
    ready = await obs_client.get("/readyz")
    assert ready.status_code == 200
    assert ready.json()["status"] == "ready"
    assert ready.json()["version"] == settings.app_version

    # Exercise RRF query path so embedding cache metrics increment deterministically
    await obs_client.get("/api/v1/memory/obs_player/query", params={"q": "Veyl crypt memory"})
    await obs_client.get("/api/v1/memory/obs_player/query", params={"q": "Veyl crypt memory"})

    metrics_resp = await obs_client.get("/metrics")
    assert metrics_resp.status_code == 200
    assert metrics_resp.headers["content-type"].startswith("text/plain")
    body = metrics_resp.text
    assert "# TYPE edrath_memory_http_requests_total counter" in body
    assert "# TYPE edrath_memory_http_rate_limited_total counter" in body
    assert "edrath_memory_embedding_cache_hits" in body
    assert "edrath_memory_http_latency_avg_ms" in body


async def test_openapi_metadata_and_tags_exposed(obs_client: AsyncClient) -> None:
    schema_resp = await obs_client.get("/openapi.json")
    assert schema_resp.status_code == 200
    payload = schema_resp.json()
    assert payload["info"]["version"] == settings.app_version
    assert "hybrid-RAG" in payload["info"]["summary"]
    tag_names = {tag["name"] for tag in payload.get("tags", [])}
    assert {"Memory", "World", "Telemetry", "Health", "Observability"} <= tag_names
