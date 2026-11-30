# Lumen development rules

## Scope and quality

- Work only in this repository. Never inspect other local projects or use them as reference.
- Build a C++20 static engine library, a separate editor, and a standalone runtime.
- Windows, macOS, and Ubuntu 24+ are target platforms. A platform is supported only after its build and relevant integration tests pass there.
- Never represent planned features, headless checks, or compile-only checks as validated rendering or platform support.
- Keep implementation and verification status in Docs/Status.md current.
- Do not introduce success-returning placeholders, silent fallback renderers, or disabled tests to hide failures.
- Use RAII, explicit ownership, validated external input, bounded processing, and actionable errors.
- Keep mutable scenes on their owning thread. Never retain component references across structural mutations.
- Use pinned, verified dependencies. Preserve licenses in distributions.

## Style

Follow Hazel conventions: PascalCase types, functions, enum values, and public struct fields; camelCase parameters and local variables; m_ prefix for instance fields; s_ for static fields; LUMEN_ for macros. Use tabs, Allman braces, .h/.cpp pairs, and namespace Lumen. See .clang-format. Use fixed-width integers for persistent identifiers, enum class, const correctness, and explicit constructors. Avoid using-directives in headers and owning raw pointers.

## Feature workflow

1. Read Docs/Architecture.md and the relevant repository skill.
2. Define ownership, failure behavior, serialized representation, and API before adding a feature.
3. Implement a complete, reviewable unit. UI and agent commands must share the same validation and mutation functions.
4. Add meaningful unit and integration coverage: boundaries, failure paths, lifecycle, persistence, and regression cases.
5. Extend Assets/FeatureLab and the feature coverage manifest for every new component and scripting function. Coverage must fail when the manifest misses a registered feature.
6. Run Debug and Release CTest suites. Run sanitizers where supported. Graphics work also requires validation layers and image/readback tests on a real supported device.
7. Review the diff for correctness, style, ownership, errors, dependencies, portability, and test adequacy before committing. Record actual results and unresolved issues in Docs/Reviews.md.
8. Commit only reviewed work with passing applicable tests. Push to the authorized remote without force pushing or overwriting existing history.

## Repository skills

- Skills/engine-feature/SKILL.md: component and engine development.
- Skills/verify-and-review/SKILL.md: automated validation and pre-commit review.
- Skills/author-game/SKILL.md: scene authoring through the agent interface.

Do not delegate work to additional agents unless the user explicitly requests it.
