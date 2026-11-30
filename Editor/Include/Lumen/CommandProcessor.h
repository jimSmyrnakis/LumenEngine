#pragma once

#include "Lumen/ScriptRuntime.h"

namespace Lumen
{

	class CommandProcessor
	{
	public:
		explicit CommandProcessor(const std::filesystem::path& projectRoot);
		Json Execute(const Json& request);
		const Scene& GetScene() const { return m_Scene; }

	private:
		void Export(const std::filesystem::path& destination, const std::filesystem::path& runtime);
		Project m_Project;
		Scene m_Scene;
	};

} // namespace Lumen
