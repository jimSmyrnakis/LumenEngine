# Lumen

A C++20 game engine under active development for Windows, macOS, and Ubuntu 24+.

**Current milestone: tested headless scene and scripting foundation. This is not yet a production-ready 3D engine.** The visual editor, GLFW/NVRHI Vulkan renderer, physics simulation, and audio playback are not implemented. See [implementation status](Docs/Status.md).

Implemented: a static core library, separate editor and runtime executables, typed entity components, validated versioned JSON scenes, prefabs, isolated Lua behavior, bounded fixed-step scheduling, an agent-friendly JSON-lines editor interface, and standalone headless export. GLM, Lua, and JSON dependencies use fixed versions and SHA-256-verified archives.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Requires CMake 3.24+, Ninja, a C++20 compiler, and Python 3 for integration tests. On Windows use a compiler developer shell, or the workspace-local portable toolchain described in [Building](Docs/Building.md). No other local project is used as a reference.

```sh
Build/Debug/bin/LumenEditor --project Assets/FeatureLab
```

Send one JSON object per input line:

```json
{"command":"capabilities"}
{"command":"load","path":"Scene.json"}
{"command":"simulate","frames":120,"dt":0.016666666666666666}
```

The editor currently provides a command interface, not a GUI. Runtime is a finite headless runner. FeatureLab checks every implemented component schema and scripting function; it does not test unimplemented graphics, physics, or audio systems.

- [Architecture](Docs/Architecture.md)
- [Build and verification](Docs/Building.md)
- [Agent protocol](Docs/AgentProtocol.md)
- [Lua scripting](Docs/Scripting.md)
- [Development rules](AGENTS.md)
- [Review and test evidence](Docs/Reviews.md)
- [Third-party notices](ThirdPartyNotices.txt)
