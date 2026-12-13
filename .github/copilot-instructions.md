# GitHub Copilot Instructions for *Edrath: The World That Forgot Tomorrow*

This repository pairs an **Unreal Engine 5.5+ (C++20 + HLSL)** Action-RPG vertical slice & campaign architecture (`Source/Edrath/`, `Shaders/`, `Config/`, `Content/`) with a **FastAPI + SQLAlchemy 2.0 Async** persistent memory & telemetry microservice (`Services/MemoryAPI/`).

## Repository Architecture Map
- `Source/Edrath/Public/` & `Source/Edrath/Private/`:
  - `Core/`: GameInstance, GameModeBase, PlayerController, SaveSubsystem (CRC-32C snapshot digest), NetworkUtils (SSRF blocking), AudioSubsystem, Scalability & Hardware Optimization (8 GB VRAM budget ceiling), VisualFX, TelemetrySubsystem (crash-safe `.uploading`/`.corrupt` spool replay).
  - `Camera/`: `UEdrathDualCameraComponent` (`ExteriorBirdsEye` 45-degree isometric yaw vs `InteriorThirdPerson` OTS) & `AEdrathInteriorTransitionVolume` (cached roof fading).
  - `BlackClock/`: `UBlackClockComponent`, `UEchoCombatComponent` (120-frame Hermite frame buffer), `APossibilityShiftActor`, `UEdrathCombatFeedbackSubsystem`.
  - `Narrative/`: `UEdrathNarrativeSubsystem`, `UEdrathForensicSubsystem`, `UEdrathQuestSubsystem`, `UEdrathMemoryBridgeSubsystem` (bi-temporal REST client), `AForensicClueActor`, `AMemoryAnchorActor`.
  - `Character/`, `World/`, `UI/`, `Tests/`: Kael, companions, bosses (`FirstArchivist`, `Maevra`), Acts 1–6 directors, Slate/UMG HUD & automation test suites (`EdrathPreAlphaAutomationTest.cpp`).
- `Shaders/`: Custom HLSL reality shaders (`PossibilityDissolve.usf`, `MemoryEchoGhost.usf`, `PackedRGBACustomizer.usf`).
- `Services/MemoryAPI/`: Async Python 3.12 REST API (`app/api/v1/endpoints/`, `app/services/`, `app/repositories/`, `app/models/`, `app/schemas/`, `app/core/`) providing cross-session memory, bi-temporal knowledge graph, hybrid BM25 + 128-dim vector RRF search, telemetry analytics, Prometheus `/metrics`, and HMAC-SHA256 BOLA isolation.
- `Scripts/ValidateProjectIntegrity.ps1` & `.github/workflows/ue5-syntax-and-test-check.yml`: Automated structural, UHT reflection, delegate cleanup, LF line-ending, test-uniqueness, Ruff, and Pytest gates.

## Non-Negotiable Repository Rules
1. **Engine & C++ Standard:** Target UE 5.5+ with `CppStandardVersion.Cpp20`. Keep every reflected `.h` file IWYU-compliant with `*.generated.h` as the strict final `#include`.
2. **LF Line Endings & Cleanliness:** Every file under `Source/`, `Shaders/`, and `Config/` MUST use LF (`\n`) endings and contain zero `TODO`, `FIXME`, `PLACEHOLDER`, or `NOT IMPLEMENTED` markers.
3. **Lifecycle & Tick Discipline:** Every runtime `AddDynamic` or `AddUniqueDynamic` binding in `Source/Edrath/Private/` MUST have matching `RemoveDynamic` cleanup in `EndPlay` or `Deinitialize`. Use event-driven tick dormancy (`SetActorTickEnabled` / `SetComponentTickEnabled`) instead of unconditional per-frame `Tick`.
4. **Dual Camera & Black Clock Contracts:** Exterior exploration uses `ExteriorBirdsEye`; interiors use `InteriorThirdPerson`. Timeline mutations, memory reconstruction, and Echo Strikes route through `UBlackClockComponent` and `UEdrathNarrativeSubsystem`.
5. **Security & Error Standards (`Services/MemoryAPI/`):** Enforce `VerifiedPlayerId` (`get_verified_player_id`), strict Pydantic `ConfigDict(extra="forbid", strict=True)` DTOs, RFC 9457 `application/problem+json` error payloads, SQL-backed `PlayerSlotEpoch` fencing for background tasks, and `FEdrathNetworkUtils::IsServiceUrlSafe` SSRF blocking in UE5 HTTP subsystems.

## Verification Commands
```powershell
# UE5 C++ headers, delegates, LF endings & automation suite uniqueness:
powershell -ExecutionPolicy Bypass -File .\Scripts\ValidateProjectIntegrity.ps1

# Persistent Memory REST API lint & tests:
cd Services\MemoryAPI
uv run ruff check app tests
uv run pytest -v
```
