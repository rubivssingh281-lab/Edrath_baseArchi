from __future__ import annotations

import time
from collections.abc import AsyncGenerator, Awaitable, Callable
from contextlib import asynccontextmanager
from typing import Annotated

from fastapi import Depends, FastAPI, HTTPException, Request, Response, status
from fastapi.exceptions import RequestValidationError
from fastapi.middleware.gzip import GZipMiddleware
from fastapi.responses import JSONResponse
from sqlalchemy import text
from sqlalchemy.ext.asyncio import AsyncSession

from app.api.v1.router import api_router
from app.core.config import settings
from app.core.database import engine, get_db, init_db
from app.schemas.memory import ProblemDetail


@asynccontextmanager
async def lifespan(_app: FastAPI) -> AsyncGenerator[None, None]:
    """Initializes async SQL schema on startup and cleanly disposes pools on shutdown."""
    await init_db()
    yield
    await engine.dispose()


app = FastAPI(
    title=settings.app_name,
    version=settings.app_version,
    lifespan=lifespan,
)
app.add_middleware(GZipMiddleware, minimum_size=512)


@app.middleware("http")
async def security_and_timing_headers(
    request: Request,
    call_next: Callable[[Request], Awaitable[Response]],
) -> Response:
    """Attaches latency telemetry and anti-sniffing/no-store security headers."""
    started = time.perf_counter()
    response = await call_next(request)
    elapsed_ms = (time.perf_counter() - started) * 1000.0
    response.headers["X-Process-Time-Ms"] = f"{elapsed_ms:.2f}"
    response.headers["X-Content-Type-Options"] = "nosniff"
    if request.url.path.startswith("/api/"):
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
    return {"status": "ready"}


app.include_router(api_router, prefix="/api/v1")
