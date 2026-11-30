---
name: engine-feature
description: Implement or extend Lumen engine components, systems, persistence, and scripting APIs.
---

Read AGENTS.md and Docs/Architecture.md. Trace existing ownership before changing lifecycle behavior. All input passes through shared validators; scene loading must be transactional. Keep persistent entity IDs stable and reject duplicate IDs. Never reuse deleted IDs within a scene. A system iterates a snapshot and revalidates IDs after callbacks. Add a regression for destruction or creation during callbacks when applicable. Keep third-party headers out of unrelated public APIs. Document schema changes and reject unsupported versions. Add feature examples and assertions to FeatureLab, and register component/API coverage. Run the verification skill before commit.
