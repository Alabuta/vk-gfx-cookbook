module;

#include <span>

#include <volk.h>

module vkgc.vulkan_resource_helpers;

namespace vkgc
{
    VkFormat first_format_with_features(
        VkPhysicalDevice physical_device,
        std::span<VkFormat const> const candidates,
        VkFormatFeatureFlags const required_features)
    {
        for (auto const candidate : candidates)
        {
            VkFormatProperties2 properties{
                .sType{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2},
                .pNext{nullptr},
                .formatProperties{}
            };

            vkGetPhysicalDeviceFormatProperties2(physical_device, candidate, &properties);

            if ((properties.formatProperties.optimalTilingFeatures & required_features) == required_features)
            {
                return candidate;
            }
        }

        return VK_FORMAT_UNDEFINED;
    }
}
