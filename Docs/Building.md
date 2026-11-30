# Building and testing

## Standard development environment

Use CMake 3.24+, Ninja, a C++20 compiler (MSVC, Clang, or GCC), and Python 3. Windows needs a compiler developer shell for Ninja/MSVC. Ubuntu 24+ can install cmake, ninja-build, g++, and python3 from its package manager. macOS needs Xcode command-line tools, CMake, and Ninja.

Run `cmake --preset debug`, `cmake --build --preset debug`, then `ctest --preset debug`. Repeat with `release`. Linux/macOS additionally support the `asan` preset with AddressSanitizer and UndefinedBehaviorSanitizer. Do not use the sanitizer preset on Windows.

The first configure downloads source archives for GLM 1.0.1, nlohmann/json 3.11.3, and Lua 5.4.8. SHA-256 checksums are required in CMake/Dependencies.cmake. For offline builds set `-DLUMEN_DEPENDENCY_CACHE=/absolute/path/to/archives`. A missing cached file falls back to its pinned URL. Source trees and build products stay in Build, never in another local project.

The Windows CI job uses Visual Studio 2022's multi-configuration generator; pass `--config Debug` to build and `-C Debug` to CTest. The workflow also builds Debug and Release on Ubuntu 24.04 and macOS 15, with a separate Linux sanitizer job. Configured workflows do not prove platform support until they pass.

## Workspace-local portable Windows toolchain

The initial development environment lacked CMake and a compiler on PATH. Portable tools were downloaded into the ignored .tools directory from their upstream GitHub releases and checked against release SHA-256 digests:

| Tool archive | SHA-256 |
| --- | --- |
| llvm-mingw-20261117-ucrt-x86_64.zip | 4d002e330a0f703625aa5ccbc37e96f8f824413e163bfc7336774aabd2c3a412 |
| cmake-4.5.1-windows-x86_64.zip | bfe6eadb245dc8213e0d3feea316b520cb2aae92f5667ffd76059ba6b05c430c |
| ninja-win.zip | 07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65 |

Expected directories: `.tools/llvm/llvm-mingw-20261117-ucrt-x86_64/bin`, `.tools/cmake/cmake-4.5.1-windows-x86_64/bin`, and `.tools/ninja`. Dependency archives live in `.tools/dependencies`. Once installed, `./Tools/Build.ps1 -Preset debug` configures, builds, and tests with a temporary process PATH. It makes no global installation changes. Repeat with `release`.

MinGW application targets link the C++ runtime statically. The export integration test removes compiler directories from PATH before launching the exported executable. Platform runtime redistributables and license auditing for production packaging remain release gates.

## Test layers

- Lumen.Unit: scene lifecycle, transactional edits, schema validation, path handling, persistence, fixed-step scheduling, Lua limits and lifecycle, editor behavior, and feature coverage manifest.
- Lumen.FeatureLab: 120 headless frames exercising every registered component and Lua function.
- Lumen.ProtocolAndExport: a real editor process, success/error responses, authoring, save/load, simulation isolation, prefab operations, export rejection cases, relocation, and exported runtime execution.

Original generated fixtures can be regenerated with `python Tools/GenerateFeatureLab.py`. Do not overwrite the manually authored Behavior.lua or coverage manifest. GPU regression tests must be added alongside the renderer.
