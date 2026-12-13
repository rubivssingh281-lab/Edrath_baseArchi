---
applyTo: "Source/**/*.{h,cpp,cs}"
---
# Unreal Engine 5.5+ C++20 Guidelines (`Source/Edrath`)

1. **UHT Reflection & Include Ordering:**
   - Every header containing `UENUM`, `USTRUCT`, `UCLASS`, `UPROPERTY`, or `UFUNCTION` MUST place `#include "<ClassName>.generated.h"` as the **exact last `#include`** in the file.
   - Headers under `Source/Edrath/Public/` using `FHitResult` MUST explicitly `#include "Engine/HitResult.h"`.
   - Keep `PrimaryActorTick.bStartWithTickEnabled = false` unless continuous frame stepping is genuinely active; toggle tick cleanly via an `UpdateTickDormancy()` helper.
2. **Delegate & Memory Safety:**
   - Use `AddUniqueDynamic` when binding delegates to avoid duplicate subscriptions.
   - Store weak pointers (`TWeakObjectPtr`) to external components/actors and ALWAYS unbind via `RemoveDynamic` inside `EndPlay` or `Deinitialize`.
   - Pre-reserve bounded arrays and pass `EAllowShrinking::No` on ring-buffer pops.
3. **Unified Interaction & Combat Contracts:**
   - Interactive world props/NPCs/quest altars MUST implement `IEdrathInteractableInterface` (`CanInteract_Implementation`, `GetInteractionPrompt_Implementation`, `GetInteractionTargetName_Implementation`, `ExecuteInteraction_Implementation`).
   - Combat enemies vulnerable to Echo Strikes MUST implement `IEdrathChronalCombatInterface`.
4. **HTTP & Serialization Hygiene:**
   - Route all outbound HTTP requests through `FEdrathNetworkUtils::CreateAuthenticatedJsonRequest` after verifying `FEdrathNetworkUtils::IsServiceUrlSafe` (blocks credentials-in-URL, `0.0.0.0`, and `169.254.*`).
   - Use `FJsonSerializer` / `TJsonWriterFactory` instead of manual string concatenation for JSON payloads.
5. **Tests & Integrity:**
   - Give every `IMPLEMENT_SIMPLE_AUTOMATION_TEST` a globally unique class name and test path under `"Edrath.PreAlpha.*"`.
   - Ensure LF line endings and verify `.\Scripts\ValidateProjectIntegrity.ps1` exits with `0 ERRORS`.
