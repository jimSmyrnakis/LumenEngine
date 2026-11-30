#include "Lumen/Platform.h"

#include <stdexcept>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace Lumen
{
	std::filesystem::path GetExecutableDirectory()
	{
#ifdef _WIN32
		std::vector<wchar_t> buffer(512);
		while (buffer.size() <= 32768)
		{
			const auto count = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
			if (count == 0)
				throw std::runtime_error("Cannot determine executable path");
			if (count < buffer.size())
				return std::filesystem::path(std::wstring(buffer.data(), count)).parent_path();
			buffer.resize(buffer.size() * 2);
		}
		throw std::runtime_error("Executable path exceeds platform limit");
#elif defined(__APPLE__)
		uint32_t size = 0;
		_NSGetExecutablePath(nullptr, &size);
		std::vector<char> buffer(size);
		if (_NSGetExecutablePath(buffer.data(), &size) != 0)
			throw std::runtime_error("Cannot determine executable path");
		return std::filesystem::canonical(buffer.data()).parent_path();
#elif defined(__linux__)
		return std::filesystem::canonical("/proc/self/exe").parent_path();
#else
#error Unsupported Lumen platform
#endif
	}
} // namespace Lumen
