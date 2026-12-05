from __future__ import annotations

from pydantic import ConfigDict, Field
from pydantic_settings import BaseSettings


class MemorySettings(BaseSettings):
    """Typed environment settings governing DB connections, retention limits, and auth."""

    model_config = ConfigDict(
        env_prefix="EDRATH_MEMORY_",
        extra="ignore",
        str_strip_whitespace=True,
    )

    app_name: str = "Edrath Character & World Memory Service"
    app_version: str = "0.2.0"
    database_url: str = "sqlite+aiosqlite:///./edrath_memory.db"
    api_token: str = Field(
        default="edrath-dev-local-token",
        min_length=8,
        description=(
            "Shared API bearer/header token; override via EDRATH_MEMORY_API_TOKEN in prod."
        ),
    )
    signing_secret: str = Field(
        default="edrath-dev-player-hmac-signing-key",
        min_length=16,
        description=(
            "HMAC-SHA256 secret for player-scoped BOLA tokens "
            "(override via EDRATH_MEMORY_SIGNING_SECRET)."
        ),
    )
    require_player_scope_token: bool = False
    max_context_turns: int = Field(default=50, ge=1, le=200)
    summary_compaction_threshold: int = Field(default=16, ge=4, le=100)
    db_pool_size: int = Field(default=5, ge=1, le=50)
    rate_limit_requests_per_minute: int = Field(default=600, ge=5, le=100_000)
    rate_limit_window_seconds: float = Field(default=60.0, ge=1.0, le=3600.0)


settings = MemorySettings()
