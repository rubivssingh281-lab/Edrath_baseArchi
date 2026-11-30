from __future__ import annotations

from fastapi import APIRouter

from app.api.v1.endpoints.memory import router as memory_router
from app.api.v1.endpoints.telemetry import router as telemetry_router

api_router = APIRouter()
api_router.include_router(memory_router)
api_router.include_router(telemetry_router)
