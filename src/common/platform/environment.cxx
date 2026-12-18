module;

#include <cstdlib>
#include <string>

module vkgc.environment;

namespace vkgc
{
    std::string read_environment_variable(char const* const name)
    {
#if defined(_MSC_VER)
        // The MSVC CRT deprecates getenv.
        char* buffer{nullptr};
        std::size_t size{0};
        if (_dupenv_s(&buffer, &size, name) != 0 || buffer == nullptr)
        {
            return {};
        }

        std::string value{buffer};
        std::free(buffer);
        return value;
#else
        char const* const value = std::getenv(name);
        return value != nullptr ? value : std::string{};
#endif
    }
}
