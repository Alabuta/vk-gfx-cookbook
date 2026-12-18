module;

#include <array>

#include <volk.h>

module vkgc.vulkan_debug_labels;

namespace vkgc
{
#if VKGC_DEBUG_VULKAN
    namespace
    {
        VkDebugUtilsLabelEXT make_label(char const* const name, std::array<float, 4> const& color)
        {
            return {
                .sType{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT},
                .pNext{nullptr},
                .pLabelName{name},
                .color{color[0], color[1], color[2], color[3]}
            };
        }
    }
#endif

    void begin_debug_label(
        [[maybe_unused]] VkCommandBuffer command_buffer,
        [[maybe_unused]] char const* const name,
        [[maybe_unused]] std::array<float, 4> const& color)
    {
#if VKGC_DEBUG_VULKAN
        auto const label = make_label(name, color);
        vkCmdBeginDebugUtilsLabelEXT(command_buffer, &label);
#endif
    }

    void end_debug_label([[maybe_unused]] VkCommandBuffer command_buffer)
    {
#if VKGC_DEBUG_VULKAN
        vkCmdEndDebugUtilsLabelEXT(command_buffer);
#endif
    }

    void begin_queue_debug_label(
        [[maybe_unused]] VkQueue queue,
        [[maybe_unused]] char const* const name,
        [[maybe_unused]] std::array<float, 4> const& color)
    {
#if VKGC_DEBUG_VULKAN
        auto const label = make_label(name, color);
        vkQueueBeginDebugUtilsLabelEXT(queue, &label);
#endif
    }

    void end_queue_debug_label([[maybe_unused]] VkQueue queue)
    {
#if VKGC_DEBUG_VULKAN
        vkQueueEndDebugUtilsLabelEXT(queue);
#endif
    }
}
