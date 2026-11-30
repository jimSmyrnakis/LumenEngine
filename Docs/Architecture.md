# Lumen architecture

Lumen uses C++20 with a static engine library and separate editor and runtime executables. Status.md distinguishes implemented behavior from release requirements.

## Ownership and data

A scene owns entities keyed by monotonically allocated IDs. The signed 63-bit subset preserves Lua integer round trips. Name and transform are mandatory. Optional typed components describe camera, mesh, light, rigid body, script, and audio state. Components are data; systems own external resources. Scene access is single-threaded. Mutations validate complete candidates before replacement. References must not survive structural mutations.

Versioned scene JSON rejects unknown fields and invalid values and loads transactionally. Project-relative asset paths resolve against a canonical root. Prefabs use the entity schema and get fresh IDs on instantiation.

## Execution

Each scripted entity has an isolated Lua VM. Updates iterate an ID snapshot; newly created scripts start on the following update. Destruction prevents subsequent updates. Script errors propagate with entity context and stop simulation. Scripts are trusted project code: library restrictions and instruction limits are defensive controls, not a security sandbox.

A fixed-step accumulator bounds catch-up and reports dropped wall time. Headless runs use explicit frame counts and deltas. Editor and agent operations share the engine's validated scene API. The runtime does not link editor code.

## Planned services and release gates

- GLFW: windows and input. Vulkan platform layer: instance, device, surface, swapchain. NVRHI: GPU resources and commands.
- GLM math; right handed, +Y up, forward -Z, meters, radians, depth [0, 1].
- glTF 2.0 import and metallic/roughness PBR; explicit texture color spaces.
- HDR pipeline, GGX IBL, cascaded soft shadows, SSAO, tone mapping. Require numerical and GPU validation per pass.
- Jolt physics with fixed steps, lifetime tests, collision callbacks, and scene synchronization.
- miniaudio with device-loss, voice lifetime, and headless coverage.
- macOS Vulkan via MoltenVK requires a compatibility spike: upstream NVRHI documents Windows/Linux, not macOS. Do not claim macOS graphics support before validation.
- Visual editor: shared command layer, undo, hierarchy, inspectors, viewport, and transform gizmos.
- Export: new directory, validated scene, assets, standalone runtime, dependency notices. Native packaging, dependency collection, signing/notarization, and GPU checks are additional release gates.

## References

- [Hazel naming guide](https://docs.hazelengine.com/HazelForEngineers/DeveloperGuide#naming). If unavailable, verify against [Hazel Scene.h](https://github.com/TheCherno/Hazel/blob/master/Hazel/src/Hazel/Scene/Scene.h).
- [NVRHI requirements](https://github.com/NVIDIA-RTX/NVRHI#requirements).
- [Jolt Physics](https://github.com/jrouwe/JoltPhysics).
