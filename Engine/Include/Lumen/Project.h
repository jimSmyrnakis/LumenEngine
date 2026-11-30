#pragma once

#include "Lumen/Serialization.h"
#include <filesystem>

namespace Lumen
{

	inline std::filesystem::path PathFromUTF8(std::string_view text)
	{
		return std::filesystem::path(std::u8string(text.begin(), text.end()));
	}

	class Project
	{
	public:
		explicit Project(const std::filesystem::path& root);
		const std::filesystem::path& GetRoot() const { return m_Root; }
		std::filesystem::path Resolve(const std::string& relativePath) const;
		std::string ReadText(const std::string& relativePath) const;
		Json ReadJson(const std::string& relativePath) const;
		void WriteJson(const std::string& relativePath, const Json& value) const;
		Scene LoadScene(const std::string& relativePath) const;
		void SaveScene(const std::string& relativePath, const Scene& scene) const;
		EntityID Spawn(Scene& scene, const std::string& prefab) const;
		void ValidateAssets(const Scene& scene) const;
		static void ValidateAssetPath(const std::string& path);

	private:
		std::filesystem::path m_Root;
	};

} // namespace Lumen
