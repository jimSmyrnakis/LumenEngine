#pragma once

#include "Lumen/Scene.h"
#include <nlohmann/json.hpp>

namespace Lumen
{

	using Json = nlohmann::json;
	Json SerializeEntity(const EntityData& data);
	EntityData DeserializeEntity(const Json& document);
	Json SerializeScene(const Scene& scene);
	Scene DeserializeScene(const Json& document);
	Json GetComponent(const EntityData& data, const std::string& name);
	void SetComponent(Scene& scene, EntityID id, const std::string& name, const Json& value);
	Json ParseJson(const std::string& text);
	void RequireKeys(const Json& document, std::initializer_list<std::string_view> keys);
	EntityID ReadEntityID(const Json& value);

} // namespace Lumen
