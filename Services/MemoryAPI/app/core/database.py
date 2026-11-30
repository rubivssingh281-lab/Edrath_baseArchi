from __future__ import annotations

from collections.abc import AsyncGenerator

from sqlalchemy import event
from sqlalchemy.ext.asyncio import (
    AsyncEngine,
    AsyncSession,
    async_sessionmaker,
    create_async_engine,
)
from sqlalchemy.orm import DeclarativeBase

from app.core.config import settings


class Base(DeclarativeBase):
    """Declarative base for all Edrath persistent memory ORM entities."""


def build_async_engine(database_url: str) -> AsyncEngine:
    """Builds an async SQLAlchemy engine tuned for SQLite WAL concurrency or PostgreSQL pooling."""
    is_sqlite = database_url.startswith("sqlite")
    kwargs: dict[str, object] = {"pool_pre_ping": True}
    if not is_sqlite:
        kwargs["pool_size"] = settings.db_pool_size
        kwargs["max_overflow"] = 10
        kwargs["pool_recycle"] = 1800

    async_engine = create_async_engine(database_url, **kwargs)
    if is_sqlite:
        @event.listens_for(async_engine.sync_engine, "connect")
        def _set_sqlite_pragmas(dbapi_conn, _connection_record) -> None:  # type: ignore[no-untyped-def]
            cursor = dbapi_conn.cursor()
            cursor.execute("PRAGMA journal_mode=WAL;")
            cursor.execute("PRAGMA synchronous=NORMAL;")
            cursor.execute("PRAGMA foreign_keys=ON;")
            cursor.execute("PRAGMA busy_timeout=5000;")
            cursor.execute("PRAGMA cache_size=-16000;")
            cursor.execute("PRAGMA temp_store=MEMORY;")
            cursor.close()

    return async_engine


engine: AsyncEngine = build_async_engine(settings.database_url)
AsyncSessionLocal: async_sessionmaker[AsyncSession] = async_sessionmaker(
    engine,
    expire_on_commit=False,
)


async def init_db() -> None:
    """Creates database schema tables cleanly on application startup."""
    import importlib

    importlib.import_module("app.models.memory")
    importlib.import_module("app.models.telemetry")
    async with engine.begin() as conn:
        await conn.run_sync(Base.metadata.create_all)


def get_session_factory() -> async_sessionmaker[AsyncSession]:
    """Provides session factory so background extraction tasks share DI overrides safely."""
    return AsyncSessionLocal


async def get_db() -> AsyncGenerator[AsyncSession, None]:
    """Scoped Unit-of-Work AsyncSession dependency with automatic commit/rollback."""
    async with AsyncSessionLocal() as session:
        try:
            yield session
            await session.commit()
        except Exception:
            await session.rollback()
            raise
