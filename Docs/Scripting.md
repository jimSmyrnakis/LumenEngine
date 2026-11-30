# Lua behavior

Lua 5.4.8 is built as C++ so Lua errors unwind C++ binding objects. Each entity with a Script component owns an isolated VM; global variables are not shared across entities.

Optional callbacks:

```lua
function OnCreate(id)
end

function OnUpdate(id, dt)
    local transform = engine.get(id, "Transform")
    transform.Translation[1] = transform.Translation[1] + dt
    engine.set(id, "Transform", transform)
end

function OnDestroy(id)
end
```

| Function | Behavior |
| --- | --- |
| engine.create(name) | Create an entity and return its integer ID |
| engine.destroy(id) | Destroy immediately; return whether it existed |
| engine.exists(id) | Check a positive integer ID |
| engine.get(id, component) | Return a component table copy, or nil for an absent optional component |
| engine.set(id, component, value) | Validate and replace an entire component; nil removes optional components |
| engine.spawn(prefabPath) | Instantiate project-relative entity JSON with a fresh ID |
| engine.entities() | Return an ordered ID snapshot |

Vectors are dense Lua arrays indexed 1–3. Component field names and values match scene JSON. Mutating a returned table has no effect until engine.set succeeds. Unknown components, stale IDs, invalid values, cyclic/deep tables, and invalid paths raise errors. Transform cannot be removed. Script paths may be changed through the component API; old instances receive OnDestroy before replacement begins.

Updates use a scene ID snapshot. Newly created entities start their scripts on the next Update. Entities destroyed earlier in a frame do not receive updates. OnDestroy is invoked during the next synchronization or explicit Stop; its ID may already be absent, so check exists before accessing components. Stop is idempotent. The destructor only releases VMs; applications explicitly call Stop so cleanup errors can be reported. A faulted runtime cannot resume; scene mutations performed before an error are not rolled back. Editor simulation works on a disposable copy.

Base, math, table, string, and utf8 libraries are available. Filesystem/process/debug/package/coroutine APIs, dynamic loading, protected calls, and print are unavailable. Each VM has an 8 MiB Lua allocation limit and roughly one million Lua instructions per top-level execution/callback. Native library operations are not bounded by the instruction hook. Project scripts are trusted code; this is not a security sandbox. No physics, audio, rendering, input, or collision scripting API exists yet.
