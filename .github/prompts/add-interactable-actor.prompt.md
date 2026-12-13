---
mode: agent
description: Scaffold a new Edrath world actor implementing IEdrathInteractableInterface with EndPlay cleanup and UE automation test coverage.
---
Create or upgrade the target actor in `Source/Edrath/Public/World/` and `Source/Edrath/Private/World/` to implement `IEdrathInteractableInterface`:

1. Include `"Core/EdrathInteractableInterface.h"` strictly BEFORE `*.generated.h` in the header.
2. Override and implement `CanInteract_Implementation`, `GetInteractionPrompt_Implementation`, `GetInteractionTargetName_Implementation`, and `ExecuteInteraction_Implementation`.
3. Set `PrimaryActorTick.bCanEverTick = false` (or use `UpdateTickDormancy()`) and add `EndPlay` with `RemoveDynamic` cleanup for any dynamic delegates.
4. Keep LF line endings and add assertions in a unique `IMPLEMENT_SIMPLE_AUTOMATION_TEST` inside `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp`.
5. Run `.\Scripts\ValidateProjectIntegrity.ps1` and fix any warnings before finishing.
