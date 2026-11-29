from __future__ import annotations

import hmac
import re
from typing import Annotated

from fastapi import Depends, Header, HTTPException, Path, status

from app.core.config import settings

_SAFE_ID_PATTERN = re.compile(r"^[A-Za-z0-9_.-]{2,64}$")


def validate_safe_identifier(value: str, field_name: str) -> str:
    """Validates entity identifiers against strict allowlist to block injection & path traversal."""
    if not _SAFE_ID_PATTERN.match(value):
        raise HTTPException(
            status_code=status.HTTP_422_UNPROCESSABLE_CONTENT,
            detail=f"Invalid {field_name}: must match ^[A-Za-z0-9_.-]{{2,64}}$",
        )
    return value


async def verify_api_token(
    x_api_key: Annotated[str | None, Header(alias="X-API-Key")] = None,
    authorization: Annotated[str | None, Header()] = None,
) -> str:
    """Enforces constant-time token verification via X-API-Key or Bearer Authorization header."""
    presented_token: str | None = x_api_key
    if not presented_token and authorization and authorization.lower().startswith("bearer "):
        presented_token = authorization[7:].strip()

    if not presented_token or not hmac.compare_digest(
        presented_token.encode("utf-8"),
        settings.api_token.encode("utf-8"),
    ):
        raise HTTPException(
            status_code=status.HTTP_401_UNAUTHORIZED,
            detail="Invalid or missing authentication credentials",
        )
    return presented_token


async def get_verified_player_id(
    player_id: Annotated[str, Path(description="Scoped player identifier")],
    _token: Annotated[str, Depends(verify_api_token)],
) -> str:
    """Enforces authenticated access and strict player identifier formatting on every route."""
    return validate_safe_identifier(player_id, "player_id")
