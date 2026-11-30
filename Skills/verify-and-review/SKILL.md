---
name: verify-and-review
description: Build, test, review, and prepare Lumen changes for commit and push.
---

Build Debug and Release with CMake and run CTest with output on failure. Do not infer tests passed from build success. Exercise the editor protocol and exported runtime when affected. Run ASan/UBSan on supported platforms. Graphics changes require Vulkan validation and image/readback tests. Review git diff --check and the complete diff for stale IDs, callback invalidation, path escape, unbounded processing, NaNs, nontransactional loading, ABI assumptions, and unchecked errors. Fix findings, rerun affected tests, and record actual results in Docs/Reviews.md. Do not claim unexecuted checks passed. Never force-push.
