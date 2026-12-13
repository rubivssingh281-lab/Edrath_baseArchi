from __future__ import annotations

from dataclasses import dataclass, field


@dataclass(slots=True)
class RuntimeMetrics:
    """In-process RED latency and error counters with zero external dependency overhead."""

    total_requests: int = 0
    errors_4xx: int = 0
    errors_5xx: int = 0
    rate_limited_429: int = 0
    total_latency_ms: float = 0.0
    requests_by_status_bucket: dict[str, int] = field(
        default_factory=lambda: {"2xx": 0, "4xx": 0, "5xx": 0}
    )

    def record(self, status_code: int, elapsed_ms: float) -> None:
        self.total_requests += 1
        self.total_latency_ms += max(0.0, elapsed_ms)
        if 200 <= status_code < 400:
            self.requests_by_status_bucket["2xx"] += 1
        elif 400 <= status_code < 500:
            self.errors_4xx += 1
            self.requests_by_status_bucket["4xx"] += 1
            if status_code == 429:
                self.rate_limited_429 += 1
        elif status_code >= 500:
            self.errors_5xx += 1
            self.requests_by_status_bucket["5xx"] += 1

    @property
    def avg_latency_ms(self) -> float:
        if self.total_requests == 0:
            return 0.0
        return round(self.total_latency_ms / self.total_requests, 3)


runtime_metrics = RuntimeMetrics()
