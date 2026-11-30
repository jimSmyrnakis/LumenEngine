local updates = 0

function OnCreate(id)
	local apiCount = 0
	for _, value in pairs(engine) do
		assert(type(value) == "function")
		apiCount = apiCount + 1
	end
	assert(apiCount == 7, "Update feature coverage when the scripting API changes")
	assert(engine.exists(id))
	local temporary = engine.create("Transient")
	assert(engine.exists(temporary))
	assert(engine.destroy(temporary))
	assert(not engine.destroy(temporary))
	assert(not engine.exists(temporary))
	local instance = engine.spawn("Prefab.json")
	assert(engine.get(instance, "Transform").Scale[1] == 0.5)
	assert(engine.destroy(instance))
	local found = false
	for _, entity in ipairs(engine.entities()) do
		if entity == id then found = true end
	end
	assert(found)
	for _, name in ipairs({"Transform", "Camera", "Mesh", "Light", "RigidBody", "Script", "Audio"}) do
		local value = engine.get(id, name)
		assert(value ~= nil)
		engine.set(id, name, value)
		if name ~= "Transform" and name ~= "Script" then
			engine.set(id, name, nil)
			assert(engine.get(id, name) == nil)
			engine.set(id, name, value)
		end
	end
end

function OnUpdate(id, dt)
	updates = updates + 1
	assert(dt > 0 and dt <= 1)
	local transform = engine.get(id, "Transform")
	transform.Translation[1] = transform.Translation[1] + dt
	engine.set(id, "Transform", transform)
end

function OnDestroy(id)
	assert(updates > 0)
	assert(engine.exists(id))
end
