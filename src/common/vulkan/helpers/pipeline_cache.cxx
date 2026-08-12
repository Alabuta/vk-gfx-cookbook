module;

#include <cstddef>
#include <filesystem>
#include <print>
#include <vector>

#include <volk.h>

module vkgc.vulkan_resource_helpers;

import vkgc.file_io;
import vkgc.vulkan_handle;
import vkgc.vulkan_object_registry;

namespace vkgc
{
    vk_pipeline_cache_handle load_pipeline_cache(
        vulkan_object_registry& vk_object_registry,
        std::filesystem::path const& path,
        char const* const debug_name)
    {
        vk_pipeline_cache_handle cache;

        // A cache blob written by another driver, another device or another driver version is
        // rejected by create_pipeline_cache_from_data rather than trusted, so a stale file on disk
        // costs a warning and a fresh cache, never a bad pipeline.
        if (auto const cache_data = load_binary_file<std::byte>(path); !cache_data.empty())
        {
            cache = vk_object_registry.create_pipeline_cache_from_data(cache_data, debug_name);
        }

        if (cache.is_valid())
        {
            std::println("[Vulkan] : loaded pipeline cache from [{}]", path.string());
            return cache;
        }

        std::println("[Vulkan] : no pipeline cache found at [{}], creating a new one", path.string());

        return vk_object_registry.create_pipeline_cache_empty(debug_name);
    }

    bool save_pipeline_cache(
        vulkan_object_registry const& vk_object_registry,
        vk_pipeline_cache_handle const cache,
        std::filesystem::path const& path)
    {
        if (!cache.is_valid())
        {
            return false;
        }

        auto const cache_data = vk_object_registry.pipeline_cache_data(cache);
        if (cache_data.empty())
        {
            return false;
        }

        if (!save_binary_file(path, cache_data))
        {
            std::println(stderr, "[Vulkan] : Warning : failed to persist pipeline cache [{}]", path.string());
            return false;
        }

        return true;
    }
}
