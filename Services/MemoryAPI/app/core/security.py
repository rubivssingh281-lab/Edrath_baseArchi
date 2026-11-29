from __future__ import annotations

import hashlib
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


def mint_player_scope_token(player_id: str) -> str:
    """Issues an HMAC-SHA256 capability token binding requests strictly to one player_id."""
    safe_player = validate_safe_identifier(player_id, "player_id")
    signature = hmac.new(
        settings.signing_secret.encode("utf-8"),
        safe_player.encode("utf-8"),
        hashlib.sha256,
    ).hexdigest()
    return f"{safe_player}:{signature}"


def verify_player_scope_token(player_id: str, player_token: str) -> None:
    """Enforces cryptographic BOLA protection preventing cross-player path manipulation."""
    expected_token = mint_player_scope_token(player_id)
    if not hmac.compare_digest(player_token.encode("utf-8"), expected_token.encode("utf-8")):
        raise HTTPException(
            status_code=status.HTTP_403_FORBIDDEN,
            detail="Player scope token is invalid or does not match requested player_id",
        )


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
    x_player_token: Annotated[str | None, Header(alias="X-Player-Token")] = None,
) -> str:
    """Enforces auth, strict identifier allowlist, and optional HMAC player scope."""
    safe_player = validate_safe_identifier(player_id, "player_id")
    if x_player_token is not None:
        verify_player_scope_token(safe_player, x_player_token)
    elif settings.require_player_scope_token:
        raise HTTPException(
            status_code=status.HTTP_403_FORBIDDEN,
            detail="Missing required X-Player-Token header for player-scoped isolation",
        )
    return safe_player
