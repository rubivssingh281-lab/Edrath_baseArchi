# GitHub Copilot Customization & Engineering Workflow Guide

> **Applies to**: *Edrath: The World That Forgot Tomorrow* (`UE 5.5+ C++20`, `Services/MemoryAPI` FastAPI Python 3.12, `Shaders/*.usf` HLSL, and GitHub Actions CI)

This guide documents the repository-level GitHub Copilot customization hierarchy, coding-agent preflight environment, custom agents, reusable prompt templates, and Stage 11 architectural upgrades introduced across `main`.

---

## 1. Repository Instruction Hierarchy

GitHub Copilot loads instructions using a two-tier precedence model so that general conventions never crowd out domain-specific constraints:

| File | Scope (`applyTo`) | Enforced Standards |
| :--- | :--- | :--- |
| [`.github/copilot-instructions.md`](../.github/copilot-instructions.md) | Entire repository | Tech stack inventory, build/lint commands, dual-domain boundaries (`Source/Edrath` vs `Services/MemoryAPI`), zero-placeholder discipline, and static checks. |
| [`.github/instructions/ue5-cpp.instructions.md`](../.github/instructions/ue5-cpp.instructions.md) | `Source/Edrath/**/*.h`, `Source/Edrath/**/*.cpp` | UHT reflection rules (`*.generated.h` always last `#include`), `Engine/HitResult.h` inclusion when using `FHitResult`, LF line endings, `EndPlay` `RemoveDynamic` unbinding, tick dormancy, and unique `IMPLEMENT_SIMPLE_AUTOMATION_TEST` naming. |
| [`.github/instructions/memory-api.instructions.md`](../.github/instructions/memory-api.instructions.md) | `Services/MemoryAPI/**/*.py`, `Services/MemoryAPI/pyproject.toml` | `from __future__ import annotations`, Pydantic v2 strict DTOs (`extra="forbid"`), RFC 9457 `application/problem+json` error handling, `ruff` rule compliance, strict `mypy` typing, and zero blocking I/O in `async def` routes. |
| [`.github/instructions/hlsl-shaders.instructions.md`](../.github/instructions/hlsl-shaders.instructions.md) | `Shaders/**/*.usf`, `Shaders/**/*.ush` | Branchless math (`lerp`, `step`, `saturate`), `min16float` hints where safe, UE5 `View.*` uniform alignment, and LF line endings. |

Both [`Scripts/ValidateProjectIntegrity.ps1`](../Scripts/ValidateProjectIntegrity.ps1) (Check #11) and [`.github/workflows/ue5-syntax-and-test-check.yml`](../.github/workflows/ue5-syntax-and-test-check.yml) deterministically validate that `.github/copilot-instructions.md` is non-empty and every `.github/instructions/*.instructions.md` file carries a valid YAML `applyTo` frontmatter block.

---

## 2. Copilot Coding Agent Environment & Dependabot

- **Pre-Provisioned Coding Agent Environment** ([`.github/workflows/copilot-setup-steps.yml`](../.github/workflows/copilot-setup-steps.yml)):
  Installs `uv 0.5.11` and syncs frozen dev dependencies for `Services/MemoryAPI`, verifies LF/syntax tooling (`python3`, `git-lfs`), and caches test dependencies before any automated Copilot coding session starts.
- **Automated Dependency Maintenance** ([`.github/dependabot.yml`](../.github/dependabot.yml)):
  Runs weekly dependency checks every Monday for `pip` (`/Services/MemoryAPI`) and `github-actions` (`/`), capped at 5 open PRs per ecosystem.

---

## 3. Custom Copilot Agents & Reusable Prompt Templates

### Custom Agents (`.github/agents/`)

1. **`edrath-architect-reviewer`** ([`.github/agents/edrath-architect-reviewer.agent.md`](../.github/agents/edrath-architect-reviewer.agent.md)):
   Reviews UE 5.5+ C++ and HLSL pull requests against UHT/IWYU rules, `EndPlay` delegate cleanup, adaptive tick dormancy, and test uniqueness.
2. **`memory-api-engineer`** ([`.github/agents/memory-api-engineer.agent.md`](../.github/agents/memory-api-engineer.agent.md)):
   Designs and verifies `Services/MemoryAPI` endpoints, SQLite/PostgreSQL async queries, hybrid RRF recall, RFC 9457 errors, Prometheus metrics, and `pytest`/`ruff`/`mypy` checks.

### Reusable Slash Prompts (`.github/prompts/`)

- [`add-interactable-actor.prompt.md`](../.github/prompts/add-interactable-actor.prompt.md) — Scaffolds a new UE5 interactable actor implementing `IEdrathInteractableInterface` with scanner registration, `EndPlay` `RemoveDynamic` cleanup, and an automation test case.
- [`add-memory-endpoint.prompt.md`](../.github/prompts/add-memory-endpoint.prompt.md) — Scaffolds a versioned `/api/v1` FastAPI route with Pydantic v2 schema hygiene, `VerifiedPlayerId` auth, RFC 9457 errors, and `httpx.AsyncClient` pytest coverage.
- [`audit-pr-readiness.prompt.md`](../.github/prompts/audit-pr-readiness.prompt.md) — Runs the full pre-merge checklist across `ValidateProjectIntegrity.ps1`, `ruff check`, `pytest`, and changelog/readme synchronization.

---

## 4. Stage 11 Architectural & Structural Improvements

Alongside the Copilot customization stack, Stage 11 landed targeted engine and backend upgrades:

1. **Adaptive Tick Dormancy** (`UEdrathDualCameraComponent`, `AEdrathCompanionAIController`, `AEdrathPlayerController`):
   - Disabled idle baseline ticking (`bStartWithTickEnabled = false`) and added explicit wake/sleep lifecycle transitions (`WakeCameraTick()`, `UpdateTickDormancy()`).
2. **Character Locomotion Audio & Save Lookup Unification** (`AKaelCharacter`, `UEdrathSaveSubsystem`):
   - Extracted `AKaelCharacter::TriggerLocomotionFootstepAudio` and wired `AKaelCharacter::Landed` + `PerformDodge`; added `UEdrathSaveSubsystem::ResolvePlayerKael()` and camera wake on save load (`ApplySaveToWorld`).
3. **MemoryAPI Observability & Typing** (`Services/MemoryAPI/`):
   - Added `rate_limited_429` counter and `edrath_memory_http_rate_limited_total` Prometheus exposition, structured OpenAPI `OPENAPI_TAGS` and summary metadata in `app/main.py`, `[tool.mypy]` strict configuration in `pyproject.toml`, and PEP 561 `app/py.typed`.
4. **Automated Verification** (`52` UE automation suites + `tests/test_observability.py`):
   - Added `FEdrathDualCameraCompanionDormancyAndAudioTest` and `test_openapi_metadata_and_tags_exposed`.
