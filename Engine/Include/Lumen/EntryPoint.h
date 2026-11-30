#pragma once

#include <filesystem>
#include <string>
#include <vector>

// Each application implements this entry point with UTF-8 arguments on every platform.
int LumenMain(int argc, char** argv);

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
{
	std::vector<std::string> arguments;
	arguments.reserve(static_cast<size_t>(argc));
	for (int index = 0; index < argc; index++)
	{
		const auto utf8 = std::filesystem::path(argv[index]).u8string();
		arguments.emplace_back(reinterpret_cast<const char*>(utf8.data()), utf8.size());
	}
	std::vector<char*> pointers;
	pointers.reserve(static_cast<size_t>(argc) + 1);
	for (auto& argument : arguments)
		pointers.push_back(argument.data());
	pointers.push_back(nullptr);
	return LumenMain(argc, pointers.data());
}
#else
int main(int argc, char** argv)
{
	return LumenMain(argc, argv);
}
#endif
