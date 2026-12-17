add_executable(chapter01_bc7_compression main.cxx)

vkgc_configure_chapter_target(chapter01_bc7_compression)
vkgc_attach_common_sources(chapter01_bc7_compression)

target_link_libraries(chapter01_bc7_compression
    PRIVATE
        vkgc::cxx_runtime
        vkgc::warnings
        vkgc::hardening
        vkgc::no_exceptions
        vkgc::sanitizers::address
        vkgc::sanitizers::undefined
        vkgc::diagnostics
        vkgc::platform_quirks

        vkgc::dependencies::vulkan
        vkgc::dependencies::windowing
        vkgc::dependencies::texture_compression
        vkgc::dependencies::concurrency
        vkgc::dependencies::stdcxx_extras

        vkgc::config::cookbook_paths
)
