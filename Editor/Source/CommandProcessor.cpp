#include "Lumen/CommandProcessor.h"

#include <cmath>
#include <stdexcept>

namespace Lumen
{

	CommandProcessor::CommandProcessor(const std::filesystem::path& projectRoot) : m_Project(projectRoot) {}

	Json CommandProcessor::Execute(const Json& request)
	{
		const auto command = request.at("command").get<std::string>();
		if (command == "capabilities")
		{
			RequireKeys(request, {"command"});
			return {{"protocol", 1},
					{"components", ComponentNames},
					{"scriptFunctions", ScriptFunctions},
					{"commands",
					 {"capabilities", "create", "destroy", "inspect", "list", "set", "rename", "load", "save", "spawn",
					  "save_prefab", "validate", "simulate", "export"}},
					{"rendering", false},
					{"physics", false},
					{"audioPlayback", false},
					{"visualEditor", false}};
		}
		if (command == "create")
		{
			RequireKeys(request, {"command", "name"});
			return {{"id", m_Scene.CreateEntity(request.at("name").get<std::string>())}};
		}
		if (command == "destroy")
		{
			RequireKeys(request, {"command", "id"});
			return {{"destroyed", m_Scene.DestroyEntity(ReadEntityID(request.at("id")))}};
		}
		if (command == "inspect")
		{
			RequireKeys(request, {"command", "id"});
			return SerializeEntity(m_Scene.GetEntity(ReadEntityID(request.at("id"))));
		}
		if (command == "list")
		{
			RequireKeys(request, {"command"});
			return SerializeScene(m_Scene);
		}
		if (command == "set")
		{
			RequireKeys(request, {"command", "id", "component", "value"});
			SetComponent(m_Scene, ReadEntityID(request.at("id")), request.at("component").get<std::string>(),
						 request.at("value"));
			return Json::object();
		}
		if (command == "rename")
		{
			RequireKeys(request, {"command", "id", "name"});
			const auto id = ReadEntityID(request.at("id"));
			auto data = m_Scene.GetEntity(id);
			data.Name = request.at("name").get<std::string>();
			m_Scene.ReplaceEntity(id, data);
			return Json::object();
		}
		if (command == "load" || command == "save" || command == "spawn")
		{
			RequireKeys(request, {"command", "path"});
			const auto path = request.at("path").get<std::string>();
			if (command == "load")
				m_Scene = m_Project.LoadScene(path);
			else if (command == "save")
				m_Project.SaveScene(path, m_Scene);
			else
				return {{"id", m_Project.Spawn(m_Scene, path)}};
			return Json::object();
		}
		if (command == "save_prefab")
		{
			RequireKeys(request, {"command", "id", "path"});
			m_Project.WriteJson(request.at("path").get<std::string>(),
								SerializeEntity(m_Scene.GetEntity(ReadEntityID(request.at("id")))));
			return Json::object();
		}
		if (command == "validate")
		{
			RequireKeys(request, {"command"});
			m_Project.ValidateAssets(m_Scene);
			return {{"entities", m_Scene.GetEntityCount()}};
		}
		if (command == "simulate")
		{
			RequireKeys(request, {"command", "frames", "dt"});
			const auto& framesValue = request.at("frames");
			if (!framesValue.is_number_integer() || framesValue < 1 || framesValue > 10000)
				throw std::invalid_argument("frames must be an integer in [1, 10000]");
			const int frames = framesValue.get<int>();
			if (!request.at("dt").is_number())
				throw std::invalid_argument("dt must be numeric");
			const double delta = request.at("dt").get<double>();
			if (!std::isfinite(delta) || delta <= 0.0 || delta > 1.0)
				throw std::invalid_argument("dt must be in (0, 1]");
			Scene simulation = m_Scene;
			m_Project.ValidateAssets(simulation);
			ScriptRuntime scripts(simulation, m_Project);
			for (int frame = 0; frame < frames; frame++)
				scripts.Update(delta);
			scripts.Stop();
			return SerializeScene(simulation);
		}
		if (command == "export")
		{
			RequireKeys(request, {"command", "destination", "runtime"});
			Export(PathFromUTF8(request.at("destination").get<std::string>()),
				   PathFromUTF8(request.at("runtime").get<std::string>()));
			return Json::object();
		}
		throw std::invalid_argument("Unknown command: " + command);
	}

	void CommandProcessor::Export(const std::filesystem::path& destination, const std::filesystem::path& runtime)
	{
		m_Project.ValidateAssets(m_Scene);
		const auto output = std::filesystem::weakly_canonical(std::filesystem::absolute(destination));
		const auto relative = output.lexically_relative(m_Project.GetRoot());
		if (relative.empty() || (!relative.empty() && *relative.begin() != ".."))
			throw std::invalid_argument("Export directory must be outside the project asset root");
		if (std::filesystem::exists(output))
			throw std::invalid_argument("Export destination already exists");
		if (!std::filesystem::is_regular_file(runtime))
			throw std::invalid_argument("Runtime executable is missing");
		const auto notices = runtime.parent_path() / "ThirdPartyNotices.txt";
		if (!std::filesystem::is_regular_file(notices))
			throw std::invalid_argument("Runtime dependency notices are missing");
		auto staging = output;
		staging += ".staging";
		if (!std::filesystem::create_directory(staging))
			throw std::runtime_error("Export staging directory already exists");
		try
		{
			const auto game = staging / "Game";
			std::filesystem::create_directory(game);
			uintmax_t totalBytes = 0;
			size_t files = 0;
			for (const auto& entry : std::filesystem::recursive_directory_iterator(m_Project.GetRoot()))
			{
				if (++files > 10000)
					throw std::length_error("Export exceeds 10000 entries");
				if (entry.is_symlink())
					throw std::invalid_argument("Export does not accept symbolic links");
				const auto target = game / entry.path().lexically_relative(m_Project.GetRoot());
				if (entry.is_directory())
					std::filesystem::create_directory(target);
				else if (entry.is_regular_file())
				{
					totalBytes += entry.file_size();
					if (totalBytes > 1024ULL * 1024 * 1024)
						throw std::length_error("Export exceeds 1 GiB");
					std::filesystem::copy_file(entry.path(), target);
				}
				else
					throw std::invalid_argument("Unsupported file type in export");
			}
			Project(game).SaveScene("Scene.json", m_Scene);
			std::filesystem::copy_file(runtime, staging / runtime.filename());
			std::filesystem::copy_file(notices, staging / notices.filename());
			std::filesystem::rename(staging, output);
		}
		catch (...)
		{
			std::error_code error;
			std::filesystem::remove_all(staging, error);
			throw;
		}
	}

} // namespace Lumen
