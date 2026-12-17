#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <print>

#include <string>
#include <thread>

#include <filesystem>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include <stb_image_resize2.h>

#include "ktx.h"
#include "diagnostic/assert.hxx"
#include "lib/gl_format.h"

import vkgc.cookbook_paths;
import vkgc.scope_guard;

int main()
{
    namespace fs = std::filesystem;

    std::string const input_file_path{
        (fs::path{vkgc::kAssetDir} / "chapter03/rubber_duck/textures/Duck_baseColor.png").string()
    };

    int width{0};
    int height{0};
    int channels{0};

    stbi_uc* const pixels = stbi_load(input_file_path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (pixels == nullptr)
    {
        std::println(stderr, "[stb] : Warning : failed to decode base-color texture [{}]", input_file_path);
        return -1;
    }

    vkgc::scope_guard const free_pixels{[pixels] { stbi_image_free(pixels); }};

    std::println(
        "[stb] : decoded base-color texture [{}] : {}x{}, {} source channels",
        input_file_path,
        width,
        height,
        channels);

    auto const mip_levels_num = static_cast<std::uint32_t>(std::floor(std::log2(std::max(width, height))) + 1);

    ktxTexture2* ktx2_texture{nullptr};
    {
        ktxTextureCreateInfo const ktx2_texture_create_info{
            .glInternalformat{GL_SRGB8_ALPHA8},
            .vkFormat{VK_FORMAT_R8G8B8A8_SRGB},
            .pDfd{nullptr},
            .baseWidth{static_cast<uint32_t>(width)},
            .baseHeight{static_cast<uint32_t>(height)},
            .baseDepth{1u},
            .numDimensions{2u},
            .numLevels{mip_levels_num},
            .numLayers{1u},
            .numFaces{1u},
            .isArray{KTX_FALSE},
            .generateMipmaps{KTX_FALSE}
        };

        VKGC_VERIFY(ktxTexture2_Create(
            &ktx2_texture_create_info, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &ktx2_texture) == KTX_SUCCESS);
    }

    vkgc::scope_guard const free_texture2{[ktx2_texture] { ktxTexture2_Destroy(ktx2_texture); }};

    for (std::uint32_t level = 0; level < mip_levels_num; ++level)
    {
        std::size_t offset = 0;
        VKGC_VERIFY(ktxTexture2_GetImageOffset(ktx2_texture, level, 0, 0, &offset) == KTX_SUCCESS);

        stbir_resize_uint8_srgb(
            pixels,
            width,
            height,
            0,
            ktx2_texture->pData + offset,
            static_cast<std::int32_t>(std::max(1u, static_cast<std::uint32_t>(width >> level))),
            static_cast<std::int32_t>(std::max(1u, static_cast<std::uint32_t>(height >> level))),
            0,
            STBIR_RGBA);
    }

    {
        // UASTC instead of the book's ETC1S: ETC1S transcodes to BC7 mode 5 only, UASTC to the full set of BC7 modes.
        // ktxTexture2_CompressBasis would also hardcode a single encoder thread.
        ktxBasisParams basis_params{};
        basis_params.structSize = sizeof(ktxBasisParams);
        basis_params.uastc = KTX_TRUE;
        basis_params.threadCount = std::max(1u, std::thread::hardware_concurrency());
        basis_params.uastcFlags = KTX_PACK_UASTC_LEVEL_DEFAULT;

        auto const compress_start = std::chrono::steady_clock::now();

        VKGC_VERIFY(ktxTexture2_CompressBasisEx(ktx2_texture, &basis_params) == KTX_SUCCESS);

        std::chrono::duration<double, std::milli> const compress_time =
            std::chrono::steady_clock::now() - compress_start;
        std::println(
            "[ktx] : ktxTexture2_CompressBasisEx (UASTC, {} threads) took {:.2f} ms",
            basis_params.threadCount,
            compress_time.count());
    }

    {
        auto const transcode_start = std::chrono::steady_clock::now();

        VKGC_VERIFY(ktxTexture2_TranscodeBasis(ktx2_texture, KTX_TTF_BC7_RGBA, 0) == KTX_SUCCESS);

        std::chrono::duration<double, std::milli> const transcode_time =
            std::chrono::steady_clock::now() - transcode_start;
        std::println("[ktx] : ktxTexture2_TranscodeBasis took {:.2f} ms", transcode_time.count());
    }

    // The sRGB source format carries through transcoding; the KTX1 container below is declared with it.
    VKGC_CHECK(ktx2_texture->vkFormat == VK_FORMAT_BC7_SRGB_BLOCK);

    ktxTexture1* ktx1_texture{nullptr};
    {
        ktxTextureCreateInfo const ktx1_texture_create_info{
            .glInternalformat{GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM},
            .vkFormat{VK_FORMAT_BC7_SRGB_BLOCK},
            .pDfd{nullptr},
            .baseWidth{static_cast<uint32_t>(width)},
            .baseHeight{static_cast<uint32_t>(height)},
            .baseDepth{1u},
            .numDimensions{2u},
            .numLevels{mip_levels_num},
            .numLayers{1u},
            .numFaces{1u},
            .isArray{KTX_FALSE},
            .generateMipmaps{KTX_FALSE}
        };

        VKGC_VERIFY(ktxTexture1_Create(
            &ktx1_texture_create_info, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &ktx1_texture) == KTX_SUCCESS);
    }

    vkgc::scope_guard const free_texture1{[ktx1_texture] { ktxTexture1_Destroy(ktx1_texture); }};

    for (std::uint32_t level = 0; level < mip_levels_num; ++level)
    {
        std::size_t offset1 = 0;
        VKGC_VERIFY(ktxTexture_GetImageOffset(
            reinterpret_cast<ktxTexture*>(ktx1_texture), level, 0, 0, &offset1) == KTX_SUCCESS);

        std::size_t offset2 = 0;
        VKGC_VERIFY(ktxTexture2_GetImageOffset(ktx2_texture, level, 0, 0, &offset2) == KTX_SUCCESS);

        std::memcpy(
            ktx1_texture->pData + offset1,
            ktx2_texture->pData + offset2,
            ktxTexture_GetImageSize(reinterpret_cast<ktxTexture*>(ktx1_texture), level));
    }

    if (std::error_code ec; !fs::create_directories(vkgc::kCacheDir, ec) && ec)
    {
        std::println(stderr, "[io] : failed to create cache directory [{}] : {}", vkgc::kCacheDir, ec.message());
        return -1;
    }

    std::string const output_file_path{(fs::path{vkgc::kCacheDir} / "image.ktx").string()};
    VKGC_VERIFY(ktxTexture1_WriteToNamedFile(ktx1_texture, output_file_path.c_str()) == KTX_SUCCESS);

    std::println("Done...");
}
