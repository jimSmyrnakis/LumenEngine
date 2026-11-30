# Review and verification record

## 2026-11-30 — initial headless foundation

Scope: C++20 static engine, typed scene/component data, JSON persistence, Lua lifecycle/API, command editor, finite headless runtime, export, FeatureLab, development skills, and CI configuration. Graphics, a visual editor, physics simulation, and audio playback are explicitly outside the implemented milestone; see Status.md.

Pre-commit self-review covered the complete authored source and build configuration, with focused diff review of ownership/lifetimes, serialization, file boundaries, scripting, export, and tests. No independent reviewer or additional agent was used.

Findings fixed before commit:

- Replaced deprecated filesystem UTF-8 conversion with C++20 char8_t paths; added Windows wide-character application entry points and Unicode-path integration coverage.
- Preserved the next entity ID in scene files, prevented external ID imports from resurrecting stale IDs, and bounded exhaustion.
- Protected Lua callback lookup and invocation together; raw global lookup avoids unprotected metatable execution. Added regression coverage for global metatables and top-level self-destruction.
- Compiled Lua as C++ to unwind binding resources safely; tested instruction/memory failures, stale IDs, malformed/cyclic component tables, and runtime fault state.
- Fixed exact fixed-step boundary rounding and asserted exact catch-up counts.
- Added strict numeric type/range checks after a regression demonstrated JSON boolean-to-float coercion. Applied numeric validation to simulation dt.
- Bounded incoming protocol lines and serialized files. An oversized save preserves the previous file and releases its lock.
- Rejected portable-path hazards, reserved Windows device names, existing export destinations, and exports nested in the source assets.
- Used executable-relative game discovery instead of argv[0], and tested relocated exports with compiler DLL directories removed from PATH.
- Formatted authored C++ with the repository configuration and removed whitespace errors from dependency notices without changing license text.

Local verification: Windows x64, LLVM-MinGW 20261117 / Clang 23.1.6, CMake 4.5.1, Ninja, Python 3.15.0. All tools/dependencies reside in this workspace; other local projects were not inspected.

| Check | Result |
| --- | --- |
| Debug build, warnings as errors | Passed |
| Debug unit/regression cases | 57/57 passed |
| Debug FeatureLab, 120 frames | Passed |
| Debug protocol/export/relocation | Passed |
| Release build, warnings as errors | Passed |
| Release unit/regression cases | 57/57 passed |
| Release FeatureLab and protocol/export/relocation | Passed |
| clang-format dry run with warnings as errors | Passed |

Debug CTest total: 4.01 s. Release CTest total: 2.24 s. Logs are generated in Build/Debug/Testing/Temporary and Build/Release/Testing/Temporary. The pinned GLM dependency emits upstream CMake minimum-version deprecation notices with CMake 4.5; authored C++ compiles without warnings.

The first pushed commit passed Ubuntu 24.04 Debug/Release and Linux ASan/UBSan. Windows/MSVC was still running at this record. macOS jobs were cancelled before compilation because GitHub retired macos-14; the runner is corrected to macos-15 in the follow-up commit. GPU tests and real platform deployment tests have not run because graphics/platform deployment backends are not implemented. The supplied Hazel documentation endpoint timed out; naming conventions were checked against the supplied public Hazel source, and local formatting rules are recorded explicitly.

## CI runner correction

Reviewed change: only the macOS runner label and corresponding documentation, with no source behavior changes. GitHub annotation: `The configuration 'macos-14-arm64-us-default' is not supported`. [Upstream retirement notice](https://github.blog/changelog/2026-10-01-github-actions-macos-14-runner-image-retirement/) identifies macos-15 as a supported replacement. Validation: inspect the exact workflow diff, run whitespace checks, then verify the corrected job in CI. The installed Release runtime also passed a FeatureLab smoke run with dependency notices present beside the executable.

## Apple libc++ command-line parsing correction

The macos-15 build reached compilation and exposed unavailable floating-point `std::from_chars` in Xcode 16.4's libc++. Runtime timestep parsing now uses the existing locale-independent JSON number parser, explicitly rejects nonnumeric values and whitespace, and retains the finite (0, 1] range check. Integer frame-count parsing still uses `from_chars`.

Added black-box regression checks for decimal, exponent, and integer timesteps and rejection of NaN, infinity, overflow, booleans, strings, arrays, trailing garbage, whitespace, comma decimals, hex floats, negative values, and zero. Reviewed the source/test diff and verified formatting and whitespace checks. Local Debug and Release CTest both passed all three suites (57 unit/regression cases plus FeatureLab and expanded protocol/export tests); totals were 16.58 s and 11.19 s while builds ran concurrently.

The workflow also updates checkout to the immutable v7.0.1 commit `3d3c42e5aac5ba805825da76410c181273ba90b1`, resolved from upstream, and disables persisted checkout credentials. This removes the deprecated Node 20 action dependency. macOS compiler/test confirmation remains pending the next CI run. The previous run passed all Windows/MSVC, Ubuntu/GCC, and Linux sanitizer jobs.

## Final cross-platform confirmation

[CI run 46413451573](https://github.com/jimSmyrnakis/LumenEngine/actions/runs/46413451573) completed successfully for source commit `af9a06f7fef0d89694fc50b4a6f7178cccc8761e`. All seven jobs passed: Windows/MSVC Debug and Release, macOS 15/Apple Clang Debug and Release, Ubuntu 24.04/GCC Debug and Release, and Linux ASan/UBSan. Each job ran the unit/regression suite (57 cases), FeatureLab, and protocol/export/relocation tests, including the new command-line parsing regressions.

The final documentation-only change records those observed results and updates Status.md. Reviewed its diff and whitespace checks; no executable source or test configuration changed, so the verified source commit remains authoritative. The example export in Exports/FeatureLab uses the updated Release runtime. These checks establish the current headless milestone, not the unimplemented 3D renderer, visual editor, physics, or audio backends.
