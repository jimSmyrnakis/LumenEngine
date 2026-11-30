# Editor agent protocol v1

Run `LumenEditor --project <asset-root>`. Send UTF-8 JSON objects, one per line, on stdin. Each produces exactly one flushed stdout response: `{"ok":true,"result":...}` or `{"ok":false,"error":"..."}`. Fatal startup errors go to stderr and exit nonzero. EOF ends the session. Operations are synchronous and ordered. Requests reject unknown and missing fields. The line and JSON document limit is 16 MiB; nesting is limited to 64 levels. Query capabilities before using a feature.

| command | Additional required fields | Result |
| --- | --- | --- |
| capabilities | none | Protocol version, component/API/command names, backend availability |
| create | name | New id |
| destroy | id | destroyed boolean; false for a missing ID |
| inspect | id | Entity data |
| list | none | Complete scene document |
| set | id, component, value | Empty object; complete component replacement |
| rename | id, name | Empty object |
| load | path | Replace scene only after complete parse/validation |
| save | path | Save current scene |
| spawn | path | New id from a prefab |
| save_prefab | id, path | Save entity data without its ID |
| validate | none | Entity count after checking referenced files exist |
| simulate | frames, dt | Simulated scene copy after explicit shutdown callbacks |
| export | destination, runtime | Export to a new directory outside the project asset root |

Paths for scene and asset operations are relative to the project root. Export destination and runtime paths may be absolute. Existing export destinations are rejected. Export copies project files, the selected standalone runtime, and its adjacent ThirdPartyNotices.txt. It rejects symlinks, more than 10,000 entries, and more than 1 GiB of assets. Only trusted project trees should be exported; concurrent external modification of that tree is not supported. Scene save parents must already exist. Save uses an exclusive lock directory, a temporary file, and atomic rename/replacement. An interrupted save can leave a temporary file for manual recovery; it is never silently overwritten. Atomic replacement is not a claim of power-loss durability on every filesystem.

Simulation requires integer frames in [1, 10000] and finite dt in (0, 1]. It never alters the authored scene. Runtime errors are reported, not hidden. `validate` checks schema and file existence; import, shader, audio decoding, and GPU validation require future backend-specific validators.

Components use PascalCase names and fields. See Assets/FeatureLab/Scene.json for the canonical schema. Optional components can be removed with null; Transform is mandatory. Entity IDs are positive integers below 2^63-1. JavaScript clients must preserve large IDs using a lossless JSON parser rather than binary64 Number.

The command editor has no undo stack, viewport, or live game input yet. These are explicit development milestones.
