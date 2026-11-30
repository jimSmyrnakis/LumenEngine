# Implementation status

This repository is an initial headless foundation. It is not a completed, production-ready 3D game engine.

| Area | Current state | Remaining release work |
| --- | --- | --- |
| Build | C++20 static core; separate editor/runtime; pinned GLM, Lua, JSON | Verify all target platform/compiler CI jobs |
| Scenes | Typed components, stable IDs, strict JSON, prefabs, asset path validation | Asset registry/import pipeline, migrations, undo/redo |
| Scripting | Lua entity/component API, callbacks, bounded VMs, lifecycle tests | Input, physics, audio, rendering, collision APIs, debugger |
| Agent authoring | JSON-lines command editor; discovery, edits, saves, simulation, export | Complete visual-editor parity, undo, richer diagnostics |
| Runtime/export | Finite headless runner, relocatable same-platform export | Interactive loop, platform packaging, dependency/license audits, signing |
| Rendering | Not implemented | GLFW, Vulkan/NVRHI, glTF materials/textures, PBR, HDRI IBL, shadows, SSAO, tonemapping |
| Visual editor | Not implemented | Docked UI, hierarchy, inspector, viewport, gizmos, play controls |
| Physics | Jolt selected; component schema only | Jolt integration, colliders/bodies, synchronization, scripting, tests |
| Audio | miniaudio selected; component schema only | Playback/device integration, lifecycle, scripting, tests |
| FeatureLab | Every implemented component schema and scripting function exercised | Extend for every future system and rendering pass |
| Platforms | Windows local tests; CI configured for Windows/macOS/Ubuntu | Confirm CI and real hardware/platform deployment tests |

The next vertical slice should prove GLFW + Vulkan + NVRHI device/swapchain creation and validation-clean presentation on Windows/Linux, and resolve the macOS/MoltenVK compatibility gate before renderer feature expansion. Add GPU readback tests with that slice. Then integrate glTF/PBR and the visual editor, followed by physics/audio and complete game authoring/export. Do not replace these milestones with success-returning placeholders.
