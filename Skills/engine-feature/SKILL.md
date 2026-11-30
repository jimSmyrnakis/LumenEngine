---
name: engine-feature
description: Implement Lumen components, systems, persistence, and scripting APIs.
---

Read AGENTS.md and Docs/Architecture.md. Trace ownership before changing lifecycle behavior. Route input through shared validators; load scenes transactionally. Preserve entity IDs and reject duplicates. Never reuse deleted IDs within a scene. Iterate an ID snapshot and revalidate after callbacks. Test creation and destruction during updates. Document schema changes and reject unsupported versions. Extend FeatureLab and its coverage manifest for every component and API. Run the verification skill before commit.
