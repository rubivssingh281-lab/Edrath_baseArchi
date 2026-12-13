---
applyTo: "Shaders/**/*.usf"
---
# Custom HLSL Reality Shader Guidelines (`Shaders/*.usf`)

1. **Branchless SIMD Execution:**
   - Avoid dynamic `if/else` branching over per-pixel masks inside hot fragment/custom node functions; use branchless `lerp`, `step`, `smoothstep`, and `saturate` arithmetic.
   - Prefer polynomial multiply chains (`x * x * x`) over expensive transcendental `pow()` calls on integer exponents.
2. **Engine Parameter Alignment:**
   - Keep scalar/vector parameter names synchronized with `UEdrathVisualFXSubsystem` and `ABeliefBuildingActor` (`DissolveAlpha`, `EdgeWidth`, `EdgeColor`).
   - Preserve LF (`\n`) line endings and zero placeholder markers (`TODO`/`FIXME`).
