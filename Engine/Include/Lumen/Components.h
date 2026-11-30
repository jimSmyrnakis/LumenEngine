#pragma once

#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <string_view>

namespace Lumen
{

	using EntityID = uint64_t;
	inline constexpr EntityID MaxEntityID = 0x7fffffffffffffffULL;
	inline constexpr std::array<std::string_view, 7> ComponentNames = {"Transform", "Camera", "Mesh", "Light",
																	   "RigidBody", "Script", "Audio"};

	struct TransformComponent
	{
		glm::vec3 Translation {0.0f};
		glm::vec3 Rotation {0.0f};
		glm::vec3 Scale {1.0f};
	};

	struct CameraComponent
	{
		float VerticalFOV = 1.04719755f;
		float NearClip = 0.1f;
		float FarClip = 1000.0f;
		bool Primary = false;
	};

	struct MeshComponent
	{
		std::string Asset;
		glm::vec3 BaseColor {1.0f};
		float Metallic = 0.0f;
		float Roughness = 0.5f;
	};

	struct LightComponent
	{
		glm::vec3 Color {1.0f};
		float Intensity = 1.0f;
	};

	enum class BodyType
	{
		Static,
		Dynamic,
		Kinematic
	};

	struct RigidBodyComponent
	{
		BodyType Type = BodyType::Static;
		float Mass = 1.0f;
		glm::vec3 HalfExtents {0.5f};
	};

	struct ScriptComponent
	{
		std::string Asset;
	};

	struct AudioComponent
	{
		std::string Asset;
		float Gain = 1.0f;
		bool Loop = false;
	};

	struct EntityData
	{
		std::string Name;
		TransformComponent Transform;
		std::optional<CameraComponent> Camera;
		std::optional<MeshComponent> Mesh;
		std::optional<LightComponent> Light;
		std::optional<RigidBodyComponent> RigidBody;
		std::optional<ScriptComponent> Script;
		std::optional<AudioComponent> Audio;
	};

} // namespace Lumen
