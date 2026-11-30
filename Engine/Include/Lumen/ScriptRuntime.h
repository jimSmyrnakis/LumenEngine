#pragma once

#include "Lumen/Project.h"
#include <memory>

namespace Lumen
{

	inline constexpr std::array<std::string_view, 7> ScriptFunctions = {"create", "destroy", "exists",	"get",
																		"set",	  "spawn",	 "entities"};

	class ScriptRuntime
	{
	public:
		ScriptRuntime(Scene& scene, const Project& project);
		~ScriptRuntime();
		ScriptRuntime(const ScriptRuntime&) = delete;
		ScriptRuntime& operator=(const ScriptRuntime&) = delete;
		void Update(double deltaSeconds);
		void Stop();

	private:
		struct Impl;
		std::unique_ptr<Impl> m_Impl;
	};

} // namespace Lumen
