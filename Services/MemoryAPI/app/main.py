from __future__ import annotations

import time
import uuid
from collections.abc import AsyncGenerator, Awaitable, Callable
from contextlib import asynccontextmanager
from typing import Annotated

from fastapi import Depends, FastAPI, HTTPException, Request, Response, status
from fastapi.exceptions import RequestValidationError
from fastapi.middleware.gzip import GZipMiddleware
from fastapi.responses import JSONResponse, PlainTextResponse
from sqlalchemy import text
from sqlalchemy.ext.asyncio import AsyncSession

from app.api.v1.router import api_router
from app.core.config import settings
from app.core.database import engine, get_db, init_db
from app.core.metrics import runtime_metrics
from app.core.security import rate_limiter
from app.schemas.memory import ProblemDetail
from app.services.hybrid_rag import embed_text_cached

OPENAPI_TAGS: list[dict[str, str]] = [
    {
        "name": "Memory",
        "description": "Character narrative memory ingestion and hybrid RRF recall.",
    },
    {
        "name": "World",
        "description": "World-state timeline pruning and spatial persistence.",
    },
    {
        "name": "Telemetry",
        "description": "Client runtime metrics ingestion from UE 5.5+ subsystems.",
    },
    {
        "name": "Health",
        "description": "Container liveness and async DB readiness probes.",
    },
    {
        "name": "Observability",
        "description": "Prometheus RED counters and embedding cache metrics.",
    },
]


@asynccontextmanager
async def lifespan(_app: FastAPI) -> AsyncGenerator[None, None]:
    """Initializes async SQL schema on startup and cleanly disposes pools on shutdown."""
    await init_db()
    yield
    await engine.dispose()


app = FastAPI(
    title=settings.app_name,
    version=settings.app_version,
    summary="Persistent hybrid-RAG narrative memory and telemetry API for Edrath.",
    description=(
        "Async FastAPI service providing SQLite/PostgreSQL narrative memory persistence, "
        "BM25 + cosine Reciprocal Rank Fusion (RRF) recall, RFC 9457 error responses, "
        "and Prometheus runtime telemetry."
    ),
    openapi_tags=OPENAPI_TAGS,
    lifespan=lifespan,
)
app.add_middleware(GZipMiddleware, minimum_size=512)


@app.middleware("http")
async def security_and_timing_headers(
    request: Request,
    call_next: Callable[[Request], Awaitable[Response]],
) -> Response:
    """Enforces API rate limiting, request-ID tracing, telemetry, and security headers."""
    started = time.perf_counter()
    request_id = request.headers.get("X-Request-Id") or uuid.uuid4().hex
    is_api_route = request.url.path.startswith("/api/")

    if is_api_route:
        client_host = request.client.host if request.client else "unknown"
        allowed, retry_after = rate_limiter.check_and_record(
            key=client_host,
            limit=settings.rate_limit_requests_per_minute,
            window_seconds=settings.rate_limit_window_seconds,
        )
        if not allowed:
            elapsed_ms = (time.perf_counter() - started) * 1000.0
            runtime_metrics.record(status.HTTP_429_TOO_MANY_REQUESTS, elapsed_ms)
            problem = ProblemDetail(
                title="Too Many Requests",
                status=status.HTTP_429_TOO_MANY_REQUESTS,
                detail="Rate limit exceeded; retry after cooldown.",
                instance=str(request.url.path),
            )
            return JSONResponse(
                status_code=status.HTTP_429_TOO_MANY_REQUESTS,
                content=problem.model_dump(),
                media_type="application/problem+json",
                headers={
                    "Retry-After": str(retry_after),
                    "X-Request-Id": request_id,
                    "X-Process-Time-Ms": f"{elapsed_ms:.2f}",
                    "X-Content-Type-Options": "nosniff",
                    "Cache-Control": "no-store",
                },
            )

    response = await call_next(request)
    elapsed_ms = (time.perf_counter() - started) * 1000.0
    runtime_metrics.record(response.status_code, elapsed_ms)
    response.headers["X-Request-Id"] = request_id
    response.headers["X-Process-Time-Ms"] = f"{elapsed_ms:.2f}"
    response.headers["X-Content-Type-Options"] = "nosniff"
    if is_api_route:
        response.headers["Cache-Control"] = "no-store"
    return response


@app.exception_handler(HTTPException)
async def http_exception_handler(request: Request, exc: HTTPException) -> JSONResponse:
    """Emits RFC 9457 application/problem+json responses for HTTP errors."""
    problem = ProblemDetail(
        title="Request Error",
        status=exc.status_code,
        detail=str(exc.detail),
        instance=str(request.url.path),
    )
    return JSONResponse(
        status_code=exc.status_code,
        content=problem.model_dump(),
        media_type="application/problem+json",
    )


@app.exception_handler(RequestValidationError)
async def validation_exception_handler(
    request: Request,
    exc: RequestValidationError,
) -> JSONResponse:
    """Emits RFC 9457 application/problem+json responses for schema validation errors."""
    problem = ProblemDetail(
        title="Validation Error",
        status=status.HTTP_422_UNPROCESSABLE_CONTENT,
        detail=f"Input validation failed across {len(exc.errors())} field(s).",
        instance=str(request.url.path),
    )
    return JSONResponse(
        status_code=status.HTTP_422_UNPROCESSABLE_CONTENT,
        content=problem.model_dump(),
        media_type="application/problem+json",
    )


@app.exception_handler(Exception)
async def unhandled_exception_handler(request: Request, _exc: Exception) -> JSONResponse:
    """Prevents internal stack-trace disclosure via generic RFC 9457 500 error responses."""
    problem = ProblemDetail(
        title="Internal Server Error",
        status=status.HTTP_500_INTERNAL_SERVER_ERROR,
        detail="An unexpected internal error occurred.",
        instance=str(request.url.path),
    )
    return JSONResponse(
        status_code=status.HTTP_500_INTERNAL_SERVER_ERROR,
        content=problem.model_dump(),
        media_type="application/problem+json",
    )


@app.get("/healthz", tags=["Health"])
async def liveness_probe() -> dict[str, str]:
    """Lightweight liveness probe confirming ASGI process responsiveness."""
    return {"status": "ok", "service": settings.app_name}


@app.get("/readyz", tags=["Health"])
async def readiness_probe(db: Annotated[AsyncSession, Depends(get_db)]) -> dict[str, str]:
    """Verifies injected async database session connectivity before accepting traffic."""
    await db.execute(text("SELECT 1"))
    return {"status": "ready", "version": settings.app_version}


@app.get("/metrics", tags=["Observability"], response_class=PlainTextResponse)
async def prometheus_metrics() -> PlainTextResponse:
    """Exports Prometheus-compatible RED service counters and LRU embedding cache stats."""
    cache_info = embed_text_cached.cache_info()
    lines = [
        "# HELP edrath_memory_http_requests_total Total HTTP requests handled.",
        "# TYPE edrath_memory_http_requests_total counter",
        f"edrath_memory_http_requests_total {runtime_metrics.total_requests}",
        "# HELP edrath_memory_http_errors_4xx_total Total client 4xx errors observed.",
        "# TYPE edrath_memory_http_errors_4xx_total counter",
        f"edrath_memory_http_errors_4xx_total {runtime_metrics.errors_4xx}",
        "# HELP edrath_memory_http_errors_5xx_total Total server 5xx errors observed.",
        "# TYPE edrath_memory_http_errors_5xx_total counter",
        f"edrath_memory_http_errors_5xx_total {runtime_metrics.errors_5xx}",
        "# HELP edrath_memory_http_rate_limited_total Total HTTP 429 rate-limited responses.",
        "# TYPE edrath_memory_http_rate_limited_total counter",
        f"edrath_memory_http_rate_limited_total {runtime_metrics.rate_limited_429}",
        "# HELP edrath_memory_http_latency_avg_ms Mean HTTP request latency in milliseconds.",
        "# TYPE edrath_memory_http_latency_avg_ms gauge",
        f"edrath_memory_http_latency_avg_ms {runtime_metrics.avg_latency_ms}",
        "# HELP edrath_memory_embedding_cache_hits LRU vector embedding cache hits.",
        "# TYPE edrath_memory_embedding_cache_hits counter",
        f"edrath_memory_embedding_cache_hits {cache_info.hits}",
        "# HELP edrath_memory_embedding_cache_misses LRU vector embedding cache misses.",
        "# TYPE edrath_memory_embedding_cache_misses counter",
        f"edrath_memory_embedding_cache_misses {cache_info.misses}",
        "# HELP edrath_memory_embedding_cache_size Current entries in LRU embedding cache.",
        "# TYPE edrath_memory_embedding_cache_size gauge",
        f"edrath_memory_embedding_cache_size {cache_info.currsize}",
    ]
    return PlainTextResponse(
        content="\n".join(lines) + "\n",
        media_type="text/plain; version=0.0.4; charset=utf-8",
    )


app.include_router(api_router, prefix="/api/v1")
