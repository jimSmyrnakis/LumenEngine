#include "Lumen/Project.h"

#include <cctype>
#include <fstream>
#include <stdexcept>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace Lumen
{

	Project::Project(const std::filesystem::path& root) : m_Root(std::filesystem::canonical(root))
	{
		if (!std::filesystem::is_directory(m_Root))
			throw std::invalid_argument("Project root is not a directory");
	}

	void Project::ValidateAssetPath(const std::string& path)
	{
		if (path.empty() || path.size() > 512 || path.find_first_of("\\:*?\"<>|") != std::string::npos ||
			path.find('\0') != std::string::npos || path.find("//") != std::string::npos)
			throw std::invalid_argument("Asset path must be portable and relative");
		const std::filesystem::path candidate = PathFromUTF8(path);
		if (candidate.is_absolute() || candidate.has_root_path())
			throw std::invalid_argument("Absolute asset paths are forbidden");
		for (const auto& part : candidate)
		{
			const auto utf8 = part.u8string();
			const std::string text(reinterpret_cast<const char*>(utf8.data()), utf8.size());
			if (part == ".." || part == "." || part.empty() || text.back() == '.' || text.back() == ' ')
				throw std::invalid_argument("Asset path traversal is forbidden");
			std::string stem = text.substr(0, text.find('.'));
			for (char& character : stem)
				character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
			if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" ||
				(stem.size() == 4 && (stem.starts_with("COM") || stem.starts_with("LPT")) && stem[3] >= '1' &&
				 stem[3] <= '9'))
				throw std::invalid_argument("Reserved Windows device name in asset path");
			for (char character : text)
				if (static_cast<unsigned char>(character) < 32)
					throw std::invalid_argument("Control character in asset path");
		}
	}

	std::filesystem::path Project::Resolve(const std::string& relativePath) const
	{
		ValidateAssetPath(relativePath);
		const auto candidate = std::filesystem::weakly_canonical(m_Root / PathFromUTF8(relativePath));
		auto rootPart = m_Root.begin();
		auto candidatePart = candidate.begin();
		for (; rootPart != m_Root.end(); ++rootPart, ++candidatePart)
			if (candidatePart == candidate.end() || *candidatePart != *rootPart)
				throw std::invalid_argument("Asset path escapes project root");
		if (candidatePart == candidate.end())
			throw std::invalid_argument("Asset path points to project root");
		return candidate;
	}

	std::string Project::ReadText(const std::string& relativePath) const
	{
		const auto path = Resolve(relativePath);
		if (!std::filesystem::is_regular_file(path))
			throw std::runtime_error("Asset is not a regular file: " + relativePath);
		const auto size = std::filesystem::file_size(path);
		if (size > 16 * 1024 * 1024)
			throw std::length_error("Text asset exceeds 16 MiB: " + relativePath);
		std::ifstream stream(path, std::ios::binary);
		if (!stream)
			throw std::runtime_error("Cannot read asset: " + relativePath);
		std::string text(static_cast<size_t>(size), '\0');
		stream.read(text.data(), static_cast<std::streamsize>(size));
		if (!stream || stream.peek() != std::char_traits<char>::eof())
			throw std::runtime_error("Asset changed or could not be read: " + relativePath);
		return text;
	}

	Json Project::ReadJson(const std::string& relativePath) const
	{
		return ParseJson(ReadText(relativePath));
	}
	Scene Project::LoadScene(const std::string& relativePath) const
	{
		return DeserializeScene(ReadJson(relativePath));
	}
	void Project::SaveScene(const std::string& relativePath, const Scene& scene) const
	{
		WriteJson(relativePath, SerializeScene(scene));
	}

	void Project::WriteJson(const std::string& relativePath, const Json& value) const
	{
		const auto destination = Resolve(relativePath);
		const auto temporary = Resolve(relativePath + ".tmp");
		// A per-destination directory acts as an exclusive writer lock.
		const auto lock = Resolve(relativePath + ".lock");
		if (!std::filesystem::create_directory(lock))
			throw std::runtime_error("Another writer holds scene lock: " + relativePath);
		try
		{
			if (std::filesystem::exists(temporary))
				throw std::runtime_error("Temporary scene file already exists; inspect it before retrying");
			const auto text = value.dump(2) + "\n";
			if (text.size() > 16 * 1024 * 1024)
				throw std::length_error("Serialized JSON exceeds 16 MiB limit");
			std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
			stream.write(text.data(), static_cast<std::streamsize>(text.size()));
			stream.flush();
			if (!stream)
				throw std::runtime_error("Cannot write scene: " + relativePath);
			stream.close();
			if (!stream)
				throw std::runtime_error("Cannot close scene: " + relativePath);
#ifdef _WIN32
			if (!MoveFileExW(temporary.c_str(), destination.c_str(),
							 MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
				throw std::runtime_error("Cannot replace scene file");
#else
			std::filesystem::rename(temporary, destination);
#endif
		}
		catch (...)
		{
			std::error_code error;
			std::filesystem::remove(lock, error);
			throw;
		}
		std::filesystem::remove(lock);
	}

	EntityID Project::Spawn(Scene& scene, const std::string& prefab) const
	{
		return scene.Instantiate(DeserializeEntity(ReadJson(prefab)));
	}

	void Project::ValidateAssets(const Scene& scene) const
	{
		for (const auto id : scene.GetEntityIDs())
		{
			const auto& data = scene.GetEntity(id);
			const auto check = [this](const std::string& asset)
			{
				if (!std::filesystem::is_regular_file(Resolve(asset)))
					throw std::runtime_error("Missing asset: " + asset);
			};
			if (data.Mesh)
				check(data.Mesh->Asset);
			if (data.Script)
				check(data.Script->Asset);
			if (data.Audio)
				check(data.Audio->Asset);
		}
	}

} // namespace Lumen
