#include "Lumen/CommandProcessor.h"
#include "Lumen/EntryPoint.h"

#include <iostream>

int LumenMain(int argc, char** argv)
{
	try
	{
		if (argc != 3 || std::string(argv[1]) != "--project")
		{
			std::cerr << "Usage: LumenEditor --project <asset-directory>\nJSON-line commands on stdin; responses on "
						 "stdout.\n";
			return 2;
		}
		Lumen::CommandProcessor commands(Lumen::PathFromUTF8(argv[2]));
		std::string line;
		while (std::cin.peek() != std::char_traits<char>::eof())
		{
			line.clear();
			bool oversized = false;
			char character = 0;
			while (std::cin.get(character) && character != '\n')
			{
				if (line.size() < 16 * 1024 * 1024)
					line.push_back(character);
				else
					oversized = true;
			}
			try
			{
				if (oversized)
					throw std::length_error("Command exceeds 16 MiB limit");
				const auto result = commands.Execute(Lumen::ParseJson(line));
				std::cout << Lumen::Json({{"ok", true}, {"result", result}}).dump() << std::endl;
			}
			catch (const std::exception& error)
			{
				std::cout << Lumen::Json({{"ok", false}, {"error", error.what()}}).dump() << std::endl;
			}
		}
		return std::cin.bad() ? 1 : 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}
}
