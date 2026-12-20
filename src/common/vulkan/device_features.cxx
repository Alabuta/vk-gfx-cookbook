module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <print>
#include <span>
#include <tuple>
#include <type_traits>
#include <variant>

#include <volk.h>

module vkgc.vulkan_device_features;

import vkgc.vulkan_helpers;

namespace
{
    // Common code relies on these; lessons require or request the rest through vulkan_device_info.
    auto constexpr kCommonRequiredFeatures = std::to_array<vkgc::vulkan_device_feature>({
        &VkPhysicalDeviceVulkan12Features::timelineSemaphore,
        &VkPhysicalDeviceVulkan12Features::bufferDeviceAddress,

        &VkPhysicalDeviceVulkan13Features::synchronization2,
        &VkPhysicalDeviceVulkan13Features::dynamicRendering,
        &VkPhysicalDeviceVulkan13Features::maintenance4,

        &VkPhysicalDeviceVulkan14Features::maintenance5
    });

    std::array constexpr kRequestedShaderObjectFeatures{
        &VkPhysicalDeviceShaderObjectFeaturesEXT::shaderObject
    };

    [[nodiscard]]
    auto make_features_chain() noexcept
    {
        static_assert(
            VK_HEADER_VERSION_COMPLETE < VK_MAKE_API_VERSION(0, 1, 5, 0),
            "Vulkan 1.5 headers available - extend the chain, vulkan_device_core_features and "
            "vulkan_device_feature, and re-index visit_requested_feature_sets");

#if defined(__GNUC__) || defined(__GNUG__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
        vkgc::vulkan_device_features_chain features_chain{
            VkPhysicalDeviceFeatures2{.sType{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2}},
            VkPhysicalDeviceVulkan11Features{.sType{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES}},
            VkPhysicalDeviceVulkan12Features{.sType{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES}},
            VkPhysicalDeviceVulkan13Features{.sType{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}},
            VkPhysicalDeviceVulkan14Features{.sType{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES}},
            VkPhysicalDeviceShaderObjectFeaturesEXT{.sType{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT}}
        };
#if defined(__GNUC__) || defined(__GNUG__)
#pragma GCC diagnostic pop
#endif

        return vkgc::vulkan_device_features_chain{features_chain};
    }

    // The chain's flag for `feature`; VkPhysicalDeviceFeatures sits inside VkPhysicalDeviceFeatures2.
    void set_feature_flag(
        vkgc::vulkan_device_features_chain& features_chain,
        vkgc::vulkan_device_feature const feature,
        VkBool32 const value)
    {
        std::visit(
            [&features_chain, value]<class S>(VkBool32 S::* const member)
            {
                if constexpr (std::is_same_v<S, VkPhysicalDeviceFeatures>)
                {
                    features_chain.get<VkPhysicalDeviceFeatures2>().features.*member = value;
                }
                else
                {
                    features_chain.get<S>().*member = value;
                }
            },
            feature);
    }

    [[nodiscard]]
    char const* feature_set_name(vkgc::vulkan_device_feature const feature) noexcept
    {
        std::array constexpr kNames{
            "VkPhysicalDeviceFeatures",
            "VkPhysicalDeviceVulkan11Features",
            "VkPhysicalDeviceVulkan12Features",
            "VkPhysicalDeviceVulkan13Features",
            "VkPhysicalDeviceVulkan14Features"
        };
        static_assert(kNames.size() == std::variant_size_v<vkgc::vulkan_device_feature>);

        return kNames[feature.index()];
    }

    [[nodiscard]]
    vkgc::vulkan_device_core_features query_supported_features(VkPhysicalDevice physical_device)
    {
        auto features_chain = make_features_chain();
        vkGetPhysicalDeviceFeatures2(physical_device, features_chain.as_pointer());
        return vkgc::core_features(features_chain);
    }

    // One visit per requested extension: its feature struct, the features we need from it, and the
    // extension that owns them.
    template <class C, class V>
    void visit_requested_feature_sets(C& features_chain, V&& visit)
    {
        static_assert(C::Size == 6, "Chain shape changed - update visit_requested_feature_sets");

        visit(
            features_chain.template get<5>(),
            kRequestedShaderObjectFeatures,
            VK_EXT_SHADER_OBJECT_EXTENSION_NAME);
    }
}

namespace vkgc
{
    vulkan_device_core_features core_features(vulkan_device_features_chain const& features_chain) noexcept
    {
        vulkan_device_core_features features{
            features_chain.get<0>().features,
            features_chain.get<1>(),
            features_chain.get<2>(),
            features_chain.get<3>(),
            features_chain.get<4>()
        };

        // The links would point into `features_chain`.
        std::apply([](auto&, auto&... extended) { ((extended.pNext = nullptr), ...); }, features);

        return features;
    }

    bool has_device_feature(vulkan_device_core_features const& features, vulkan_device_feature const feature) noexcept
    {
        return std::visit(
            [&features]<class S>(VkBool32 S::* const member) { return std::get<S>(features).*member == VK_TRUE; },
            feature);
    }

    bool check_device_features_support(
        VkPhysicalDevice physical_device,
        VkPhysicalDeviceProperties2 const& device_properties,
        std::span<vulkan_device_feature const> const required_features)
    {
        auto const supported_features = query_supported_features(physical_device);

        bool all_supported{true};

        auto const check = [&](std::span<vulkan_device_feature const> const features)
        {
            for (auto const feature : features)
            {
                if (all_supported && !has_device_feature(supported_features, feature))
                {
                    std::println(
                        stderr,
                        "[Vulkan] : Warning : required feature from '{}' not supported by physical device '{}'",
                        feature_set_name(feature),
                        device_properties.properties.deviceName);
                    all_supported = false;
                }
            }
        };

        check(kCommonRequiredFeatures);
        check(required_features);

        return all_supported;
    }

    std::uint32_t count_supported_device_features(
        VkPhysicalDevice physical_device,
        std::span<vulkan_device_feature const> const features)
    {
        auto const supported_features = query_supported_features(physical_device);

        return static_cast<std::uint32_t>(std::ranges::count_if(
            features,
            [&](vulkan_device_feature const feature) { return has_device_feature(supported_features, feature); }));
    }

    vulkan_device_features_chain build_device_features_chain(
        VkPhysicalDevice physical_device,
        std::span<vulkan_device_feature const> const required_features,
        std::span<vulkan_device_feature const> const requested_features,
        std::span<char const* const> const supported_requested_extensions)
    {
        auto features_chain = make_features_chain();

        for (auto const feature : kCommonRequiredFeatures)
        {
            set_feature_flag(features_chain, feature, VK_TRUE);
        }

        for (auto const feature : required_features)
        {
            set_feature_flag(features_chain, feature, VK_TRUE);
        }

        auto const supported_features = query_supported_features(physical_device);

        for (auto const feature : requested_features)
        {
            if (has_device_feature(supported_features, feature))
            {
                set_feature_flag(features_chain, feature, VK_TRUE);
            }
        }

        // Requested extension features are raised only when their extension is being enabled on the
        // device; otherwise the struct stays in the chain with every feature left VK_FALSE.
        visit_requested_feature_sets(
            features_chain,
            [&](auto& features, auto const& requested, char const* ext_name)
            {
                bool const enabled = std::ranges::any_of(
                    supported_requested_extensions,
                    [ext_name](char const* ext) { return std::strcmp(ext, ext_name) == 0; });
                if (!enabled)
                {
                    return;
                }

                for (auto m : requested)
                {
                    features.*m = VK_TRUE;
                }
            });

        return vulkan_device_features_chain{features_chain};
    }
}
