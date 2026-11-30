#include "Lumen/EntryPoint.h"
#include "Lumen/Platform.h"
#include "Lumen/ScriptRuntime.h"

#include <charconv>
#include <cmath>
#include <iostream>

int LumenMain(int argc, char** argv)
{
	try
	{
		auto projectPath = Lumen::GetExecutableDirectory() / "Game";
		std::string scenePath = "Scene.json";
		int frames = 120;
		double delta = 1.0 / 60.0;
		for (int index = 1; index < argc; index += 2)
		{
			if (index + 1 >= argc)
				throw std::invalid_argument("Missing command-line value");
			const std::string argument = argv[index];
			const std::string value = argv[index + 1];
			if (argument == "--project")
				projectPath = Lumen::PathFromUTF8(value);
			else if (argument == "--scene")
				scenePath = value;
			else if (argument == "--frames")
			{
				const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), frames);
				if (error != std::errc {} || end != value.data() + value.size())
					throw std::invalid_argument("Invalid frame count");
			}
			else if (argument == "--dt")
			{
				// Apple's libc++ does not provide floating-point from_chars on all supported toolchains.
				// Reuse the locale-independent JSON number grammar and require a complete numeric value.
				if (value.find_first_of(" \t\r\n") != std::string::npos)
					throw std::invalid_argument("Invalid timestep");
				const auto number = Lumen::ParseJson(value);
				if (!number.is_number())
					throw std::invalid_argument("Invalid timestep");
				delta = number.get<double>();
			}
			else
				throw std::invalid_argument("Unknown argument: " + argument);
		}
		if (frames < 1 || frames > 10000 || !std::isfinite(delta) || delta <= 0.0 || delta > 1.0)
			throw std::invalid_argument("Require frames in [1, 10000] and dt in (0, 1]");
		Lumen::Project project(projectPath);
		auto scene = project.LoadScene(scenePath);
		project.ValidateAssets(scene);
		Lumen::ScriptRuntime scripts(scene, project);
		for (int frame = 0; frame < frames; frame++)
			scripts.Update(delta);
		scripts.Stop();
		std::cout << Lumen::Json({{"ok", true},
								  {"mode", "headless"},
								  {"frames", frames},
								  {"scene", Lumen::SerializeScene(scene)}})
						 .dump()
				  << '\n';
		return 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << Lumen::Json({{"ok", false}, {"error", error.what()}}).dump() << '\n';
		return 1;
	}
}
