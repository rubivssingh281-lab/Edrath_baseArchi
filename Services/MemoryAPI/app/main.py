from __future__ import annotations

from collections.abc import AsyncGenerator
from contextlib import asynccontextmanager
from typing import Annotated

from fastapi import Depends, FastAPI, HTTPException, Request, status
from fastapi.exceptions import RequestValidationError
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
