#include "diagnostic/assert.hxx"

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__)
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#endif

namespace vkgc::assert_detail
{
    bool is_debugger_present() noexcept
    {
#if defined(_WIN32)
        return IsDebuggerPresent() != FALSE;
#elif defined(__linux__)
        std::FILE* const status = std::fopen("/proc/self/status", "r");
        if (status == nullptr)
        {
            return false;
        }

        std::string_view constexpr kTracerPid{"TracerPid:"};
        std::array<char, 256> line{};
        bool traced{false};
        while (std::fgets(line.data(), static_cast<int>(line.size()), status) != nullptr)
        {
            if (std::string_view{line.data()}.starts_with(kTracerPid))
            {
                traced = std::strtol(line.data() + kTracerPid.size(), nullptr, 10) != 0;
                break;
            }
        }

        std::fclose(status);
        return traced;
#else
        // No detection here, so keep trapping unconditionally.
        return true;
#endif
    }
}
