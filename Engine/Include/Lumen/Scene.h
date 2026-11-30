#pragma once

#include "Lumen/Components.h"
#include <map>
#include <nlohmann/json_fwd.hpp>
#include <vector>

namespace Lumen
{

	class Scene
	{
	public:
		EntityID CreateEntity(const std::string& name);
		EntityID Instantiate(const EntityData& data);
		void ReplaceEntity(EntityID id, const EntityData& data);
		bool DestroyEntity(EntityID id);
		bool Exists(EntityID id) const;
		const EntityData& GetEntity(EntityID id) const;
		std::vector<EntityID> GetEntityIDs() const;
		size_t GetEntityCount() const { return m_Entities.size(); }
		EntityID GetNextID() const { return m_NextID; }
		void SetNextID(EntityID nextID);
		static void Validate(const EntityData& data);

	private:
		friend Scene DeserializeScene(const nlohmann::json& document);
		void ImportEntity(EntityID id, const EntityData& data);
		std::map<EntityID, EntityData> m_Entities;
		EntityID m_NextID = 1;
	};

} // namespace Lumen
