module;

#include <cstddef>
#include <cstdint>
#include <span>

#include <volk.h>
#include "diagnostic/assert.hxx"

module vkgc.vulkan_shader_stages;

import vkgc.vulkan_helpers;

namespace vkgc
{
    inline_shader_stage inline_spirv_shader_stage(
        VkShaderStageFlagBits const stage,
        std::span<std::byte const> const shader_code,
        VkSpecializationInfo const* const specialization,
        char const* const entry_point)
    {
        VKGC_VERIFYF(
            !shader_code.empty() && (shader_code.size() % sizeof(std::uint32_t) == 0), "invalid byte code buffer size");

        return inline_shader_stage{
            VkPipelineShaderStageCreateInfo{
                .sType{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
                .pNext{nullptr},
                .flags{0},
                .stage{stage},
                .module{VK_NULL_HANDLE},
                .pName{entry_point},
                .pSpecializationInfo{specialization}
            },
            VkShaderModuleCreateInfo{
                .sType{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO},
                .pNext{nullptr},
                .flags{0},
                .codeSize{shader_code.size()},
                .pCode{reinterpret_cast<std::uint32_t const*>(shader_code.data())}
            }
        };
    }
}
