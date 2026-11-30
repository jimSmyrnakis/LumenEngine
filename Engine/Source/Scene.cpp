#include "Lumen/Scene.h"
#include "Lumen/Project.h"

#include <cmath>
#include <stdexcept>

namespace Lumen
{

	namespace
	{
		void Require(bool condition, const char* message)
		{
			if (!condition)
				throw std::invalid_argument(message);
		}

		bool Finite(const glm::vec3& value)
		{
			return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
		}

		bool Positive(const glm::vec3& value)
		{
			return Finite(value) && value.x > 0.0f && value.y > 0.0f && value.z > 0.0f;
		}

		bool Color(const glm::vec3& value)
		{
			return Finite(value) && value.x >= 0.0f && value.y >= 0.0f && value.z >= 0.0f;
		}
	} // namespace

	void Scene::Validate(const EntityData& data)
	{
		Require(!data.Name.empty() && data.Name.size() <= 255 && data.Name.find('\0') == std::string::npos,
				"Invalid entity name");
		Require(Finite(data.Transform.Translation) && Finite(data.Transform.Rotation) && Positive(data.Transform.Scale),
				"Invalid transform");
		if (data.Camera)
		{
			const auto& camera = *data.Camera;
			Require(std::isfinite(camera.VerticalFOV) && camera.VerticalFOV > 0.01f && camera.VerticalFOV < 3.13f,
					"Invalid camera FOV");
			Require(std::isfinite(camera.NearClip) && std::isfinite(camera.FarClip) && camera.NearClip > 0.0f &&
						camera.FarClip > camera.NearClip,
					"Invalid camera clipping planes");
		}
		if (data.Mesh)
		{
			Project::ValidateAssetPath(data.Mesh->Asset);
			Require(Color(data.Mesh->BaseColor) && data.Mesh->BaseColor.x <= 1.0f && data.Mesh->BaseColor.y <= 1.0f &&
						data.Mesh->BaseColor.z <= 1.0f,
					"Invalid base color");
			Require(std::isfinite(data.Mesh->Metallic) && data.Mesh->Metallic >= 0.0f && data.Mesh->Metallic <= 1.0f,
					"Invalid metallic value");
			Require(std::isfinite(data.Mesh->Roughness) && data.Mesh->Roughness >= 0.0f && data.Mesh->Roughness <= 1.0f,
					"Invalid roughness value");
		}
		if (data.Light)
			Require(Color(data.Light->Color) && std::isfinite(data.Light->Intensity) && data.Light->Intensity >= 0.0f,
					"Invalid light");
		if (data.RigidBody)
		{
			Require(data.RigidBody->Type == BodyType::Static || data.RigidBody->Type == BodyType::Dynamic ||
						data.RigidBody->Type == BodyType::Kinematic,
					"Invalid body type");
			Require(std::isfinite(data.RigidBody->Mass) && data.RigidBody->Mass > 0.0f &&
						Positive(data.RigidBody->HalfExtents),
					"Invalid rigid body");
		}
		if (data.Script)
			Project::ValidateAssetPath(data.Script->Asset);
		if (data.Audio)
		{
			Project::ValidateAssetPath(data.Audio->Asset);
			Require(std::isfinite(data.Audio->Gain) && data.Audio->Gain >= 0.0f && data.Audio->Gain <= 16.0f,
					"Invalid audio gain");
		}
	}

	EntityID Scene::CreateEntity(const std::string& name)
	{
		EntityData data;
		data.Name = name;
		return Instantiate(data);
	}

	EntityID Scene::Instantiate(const EntityData& data)
	{
		const EntityID id = m_NextID;
		ImportEntity(id, data);
		return id;
	}

	void Scene::ImportEntity(EntityID id, const EntityData& data)
	{
		Validate(data);
		if (id == 0 || id >= MaxEntityID)
			throw std::invalid_argument("Entity ID outside supported range");
		if (m_Entities.size() >= 100000)
			throw std::length_error("Scene entity limit reached");
		if (!m_Entities.emplace(id, data).second)
			throw std::invalid_argument("Duplicate entity ID");
		m_NextID = std::max(m_NextID, id + 1);
	}

	void Scene::ReplaceEntity(EntityID id, const EntityData& data)
	{
		Validate(data);
		EntityData candidate = data;
		using std::swap;
		swap(m_Entities.at(id), candidate);
	}

	bool Scene::DestroyEntity(EntityID id)
	{
		return m_Entities.erase(id) != 0;
	}
	bool Scene::Exists(EntityID id) const
	{
		return m_Entities.contains(id);
	}
	const EntityData& Scene::GetEntity(EntityID id) const
	{
		return m_Entities.at(id);
	}

	std::vector<EntityID> Scene::GetEntityIDs() const
	{
		std::vector<EntityID> result;
		result.reserve(m_Entities.size());
		for (const auto& [id, data] : m_Entities)
		{
			(void)data;
			result.push_back(id);
		}
		return result;
	}

	void Scene::SetNextID(EntityID nextID)
	{
		if (nextID < m_NextID || nextID > MaxEntityID)
			throw std::invalid_argument("Invalid next entity ID");
		m_NextID = nextID;
	}

} // namespace Lumen
