#include "Lumen/Serialization.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <stdexcept>

namespace Lumen
{

	namespace
	{
		float ReadFloat(const Json& value)
		{
			if (!value.is_number())
				throw std::invalid_argument("Expected a numeric component field");
			const double number = value.get<double>();
			if (!std::isfinite(number) || std::abs(number) > std::numeric_limits<float>::max())
				throw std::invalid_argument("Component number exceeds finite float range");
			return static_cast<float>(number);
		}

		Json Vector(const glm::vec3& value)
		{
			return Json::array({value.x, value.y, value.z});
		}

		glm::vec3 ReadVector(const Json& value)
		{
			if (!value.is_array() || value.size() != 3)
				throw std::invalid_argument("Expected a three-number vector");
			return {ReadFloat(value.at(0)), ReadFloat(value.at(1)), ReadFloat(value.at(2))};
		}

		const char* BodyName(BodyType type)
		{
			switch (type)
			{
			case BodyType::Static:
				return "Static";
			case BodyType::Dynamic:
				return "Dynamic";
			case BodyType::Kinematic:
				return "Kinematic";
			}
			throw std::invalid_argument("Unknown body type");
		}

		BodyType ReadBody(const Json& value)
		{
			const auto type = value.get<std::string>();
			if (type == "Static")
				return BodyType::Static;
			if (type == "Dynamic")
				return BodyType::Dynamic;
			if (type == "Kinematic")
				return BodyType::Kinematic;
			throw std::invalid_argument("Unknown body type");
		}
	} // namespace

	void RequireKeys(const Json& document, std::initializer_list<std::string_view> keys)
	{
		if (!document.is_object() || document.size() != keys.size())
			throw std::invalid_argument("Object contains missing or unknown fields");
		for (const auto key : keys)
			if (!document.contains(std::string(key)))
				throw std::invalid_argument("Missing field: " + std::string(key));
	}

	EntityID ReadEntityID(const Json& value)
	{
		if (!value.is_number_integer() ||
			(value.is_number_unsigned() ? value.get<uint64_t>() > MaxEntityID : value.get<int64_t>() <= 0))
			throw std::invalid_argument("Invalid entity ID");
		const auto id = value.get<EntityID>();
		if (id == 0 || id > MaxEntityID)
			throw std::invalid_argument("Invalid entity ID");
		return id;
	}

	Json SerializeEntity(const EntityData& data)
	{
		Scene::Validate(data);
		Json components = {{"Transform",
							{{"Translation", Vector(data.Transform.Translation)},
							 {"Rotation", Vector(data.Transform.Rotation)},
							 {"Scale", Vector(data.Transform.Scale)}}},
						   {"Camera", nullptr},
						   {"Mesh", nullptr},
						   {"Light", nullptr},
						   {"RigidBody", nullptr},
						   {"Script", nullptr},
						   {"Audio", nullptr}};
		if (data.Camera)
			components["Camera"] = {{"VerticalFOV", data.Camera->VerticalFOV},
									{"NearClip", data.Camera->NearClip},
									{"FarClip", data.Camera->FarClip},
									{"Primary", data.Camera->Primary}};
		if (data.Mesh)
			components["Mesh"] = {{"Asset", data.Mesh->Asset},
								  {"BaseColor", Vector(data.Mesh->BaseColor)},
								  {"Metallic", data.Mesh->Metallic},
								  {"Roughness", data.Mesh->Roughness}};
		if (data.Light)
			components["Light"] = {{"Color", Vector(data.Light->Color)}, {"Intensity", data.Light->Intensity}};
		if (data.RigidBody)
			components["RigidBody"] = {{"Type", BodyName(data.RigidBody->Type)},
									   {"Mass", data.RigidBody->Mass},
									   {"HalfExtents", Vector(data.RigidBody->HalfExtents)}};
		if (data.Script)
			components["Script"] = {{"Asset", data.Script->Asset}};
		if (data.Audio)
			components["Audio"] = {
				{"Asset", data.Audio->Asset}, {"Gain", data.Audio->Gain}, {"Loop", data.Audio->Loop}};
		return {{"Name", data.Name}, {"Components", components}};
	}

	EntityData DeserializeEntity(const Json& document)
	{
		RequireKeys(document, {"Name", "Components"});
		EntityData data;
		data.Name = document.at("Name").get<std::string>();
		const auto& components = document.at("Components");
		RequireKeys(components, {"Transform", "Camera", "Mesh", "Light", "RigidBody", "Script", "Audio"});
		const auto& transform = components.at("Transform");
		RequireKeys(transform, {"Translation", "Rotation", "Scale"});
		data.Transform = {ReadVector(transform.at("Translation")), ReadVector(transform.at("Rotation")),
						  ReadVector(transform.at("Scale"))};
		const auto& camera = components.at("Camera");
		if (!camera.is_null())
		{
			RequireKeys(camera, {"VerticalFOV", "NearClip", "FarClip", "Primary"});
			data.Camera = CameraComponent {ReadFloat(camera.at("VerticalFOV")), ReadFloat(camera.at("NearClip")),
										   ReadFloat(camera.at("FarClip")), camera.at("Primary").get<bool>()};
		}
		const auto& mesh = components.at("Mesh");
		if (!mesh.is_null())
		{
			RequireKeys(mesh, {"Asset", "BaseColor", "Metallic", "Roughness"});
			data.Mesh = MeshComponent {mesh.at("Asset").get<std::string>(), ReadVector(mesh.at("BaseColor")),
									   ReadFloat(mesh.at("Metallic")), ReadFloat(mesh.at("Roughness"))};
		}
		const auto& light = components.at("Light");
		if (!light.is_null())
		{
			RequireKeys(light, {"Color", "Intensity"});
			data.Light = LightComponent {ReadVector(light.at("Color")), ReadFloat(light.at("Intensity"))};
		}
		const auto& body = components.at("RigidBody");
		if (!body.is_null())
		{
			RequireKeys(body, {"Type", "Mass", "HalfExtents"});
			data.RigidBody = RigidBodyComponent {ReadBody(body.at("Type")), ReadFloat(body.at("Mass")),
												 ReadVector(body.at("HalfExtents"))};
		}
		const auto& script = components.at("Script");
		if (!script.is_null())
		{
			RequireKeys(script, {"Asset"});
			data.Script = ScriptComponent {script.at("Asset").get<std::string>()};
		}
		const auto& audio = components.at("Audio");
		if (!audio.is_null())
		{
			RequireKeys(audio, {"Asset", "Gain", "Loop"});
			data.Audio = AudioComponent {audio.at("Asset").get<std::string>(), ReadFloat(audio.at("Gain")),
										 audio.at("Loop").get<bool>()};
		}
		Scene::Validate(data);
		return data;
	}

	Json SerializeScene(const Scene& scene)
	{
		Json entities = Json::array();
		for (const auto id : scene.GetEntityIDs())
			entities.push_back({{"ID", id}, {"Data", SerializeEntity(scene.GetEntity(id))}});
		return {{"Version", 1}, {"NextID", scene.GetNextID()}, {"Entities", entities}};
	}

	Scene DeserializeScene(const Json& document)
	{
		RequireKeys(document, {"Version", "NextID", "Entities"});
		if (!document.at("Version").is_number_integer() || document.at("Version") != 1)
			throw std::invalid_argument("Unsupported scene version");
		const auto& entities = document.at("Entities");
		if (!entities.is_array() || entities.size() > 100000)
			throw std::invalid_argument("Invalid entity array");
		Scene scene;
		for (const auto& entity : entities)
		{
			RequireKeys(entity, {"ID", "Data"});
			scene.ImportEntity(ReadEntityID(entity.at("ID")), DeserializeEntity(entity.at("Data")));
		}
		scene.SetNextID(ReadEntityID(document.at("NextID")));
		return scene;
	}

	Json GetComponent(const EntityData& data, const std::string& name)
	{
		return SerializeEntity(data).at("Components").at(name);
	}

	void SetComponent(Scene& scene, EntityID id, const std::string& name, const Json& value)
	{
		auto document = SerializeEntity(scene.GetEntity(id));
		document.at("Components").at(name) = value;
		scene.ReplaceEntity(id, DeserializeEntity(document));
	}

	Json ParseJson(const std::string& text)
	{
		if (text.size() > 16 * 1024 * 1024)
			throw std::length_error("JSON exceeds 16 MiB limit");
		std::vector<std::set<std::string>> objectKeys;
		return Json::parse(text,
						   [&objectKeys](int depth, Json::parse_event_t event, Json& value)
						   {
							   if (depth > 64)
								   throw std::length_error("JSON nesting exceeds 64 levels");
							   if (event == Json::parse_event_t::object_start)
								   objectKeys.emplace_back();
							   else if (event == Json::parse_event_t::object_end)
								   objectKeys.pop_back();
							   else if (event == Json::parse_event_t::key &&
										!objectKeys.back().insert(value.get<std::string>()).second)
								   throw std::invalid_argument("Duplicate JSON key");
							   return true;
						   });
	}

} // namespace Lumen
