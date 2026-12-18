module;

#include <array>

#include <volk.h>

module vkgc.vulkan_debug_labels;

namespace vkgc
{
    void begin_debug_label(
        [[maybe_unused]] VkCommandBuffer command_buffer,
        [[maybe_unused]] char const* const name,
        [[maybe_unused]] std::array<float, 4> const& color)
    {
#if VKGC_DEBUG_VULKAN
        VkDebugUtilsLabelEXT const label{
            .sType{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT},
            .pNext{nullptr},
            .pLabelName{name},
            .color{color[0], color[1], color[2], color[3]}
        };

        vkCmdBeginDebugUtilsLabelEXT(command_buffer, &label);
#endif
    }

    void end_debug_label([[maybe_unused]] VkCommandBuffer const command_buffer)
    {
#if VKGC_DEBUG_VULKAN
        vkCmdEndDebugUtilsLabelEXT(command_buffer);
#endif
    }
}
