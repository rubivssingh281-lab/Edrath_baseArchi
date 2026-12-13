---
mode: ask
description: Audit repository readiness against UE5.5+ UHT/lifecycle rules, HLSL SIMD checks, and MemoryAPI security/test gates.
---
Inspect the current diff or branch and verify every gate before merging:

1. **UE5 C++ & Shaders:** Check `.\Scripts\ValidateProjectIntegrity.ps1` output (`0 ERRORS`), `*.generated.h` include order, LF line endings, `RemoveDynamic` cleanup in `EndPlay`, and branchless HLSL math.
2. **MemoryAPI:** Check `uv run ruff check app tests` and `uv run pytest -v` pass with zero failures, strict BOLA `VerifiedPlayerId`, and zero transient `*.db*` artifacts.
3. **Documentation:** Check `CHANGELOG.md`, `README.md`, and `Services/MemoryAPI/README.md` reflect all public endpoints, C++ APIs, and test suites accurately.
