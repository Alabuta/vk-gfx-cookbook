# Vulkan 3D Graphics Rendering Cookbook

Hands-on implementations following **"Vulkan 3D Graphics Rendering Cookbook — Second Edition"** by Sergey Kosarevsky, Alexey Medvedev, and Viktor Latypov (Packt, 2025).

## Chapter Roadmap

| # | Chapter | Key Topics | Status |
|---|---------|------------|--------|
| 1 | Establishing a Build Environment | CMake, GLFW, Taskflow, GLSLang, BC7 compression | Done |
| 2 | Getting Started with Vulkan | Swapchain, HelloTriangle, GLM | Done |
| 3 | Working with Vulkan Objects | Assimp, STB image loading, buffers, textures | Done (cgltf instead of Assimp) |
| 4 | Adding User Interaction and Productivity Tools | ImGui, Tracy profiler, FPS counter, cubemap, camera | — |
| 5 | Working with Geometry Data | MeshOptimizer, vertex pulling, instanced meshes, tessellation, compute | — |
| 6 | PBR Using glTF 2.0 Shading Model | Unlit, BRDF LUT, environment filtering, metallic-roughness, specular-glossiness | — |
| 7 | Advanced PBR Extensions | Clearcoat, sheen, transmission, volume, IOR, specular, emissive | — |
| 8 | Graphics Rendering Pipeline | Descriptor indexing, scene graph, large scene rendering | — |
| 9 | glTF Animations | Skinning, morphing, animation blending, lights, cameras | — |
| 10 | Image-based Techniques | Offscreen rendering, shadow mapping, MSAA, SSAO, HDR | — |
| 11 | Advanced Rendering and Optimizations | CPU/GPU culling, directional shadows, OIT, lazy loading | — |

## Prerequisites

- C++23 compiler (MSVC 19.40+, GCC 14+, or Clang 18+)
- [CMake 3.30+](https://cmake.org/download/)
- [Ninja](https://ninja-build.org/) (the generator all presets use)
- [Git](https://git-scm.com/) (on Windows, Git for Windows: KTX-Software needs its bundled bash)
- [Vulkan SDK](https://vulkan.lunarg.com/) 1.4+ (also provides the Slang compiler)
- Linux only: X11 development libraries (`libx11-dev`, `libxrandr-dev`, etc.) and at least one Vulkan WSI backend (`libwayland-dev` or `libxcb1-dev`)

## Building

```bash
# Configure (each preset gets its own build/<preset>/ directory)
cmake --preset debug

# Build everything
cmake --build build/debug

# Build a specific chapter target
cmake --build build/debug --target chapter01_glfw

# List all presets
cmake --list-presets configure
```

| Preset | Build type |
|--------|------------|
| `debug` | Debug |
| `development` | RelWithDebInfo |
| `shipping` | Release |

Each preset also has `-asan` and `-ubsan` variants (e.g. `debug-asan`). ASan on Windows requires MSVC or clang-cl; UBSan requires Clang.

Presets don't pin a compiler: run from a shell with your toolchain on `PATH`, set `CC` / `CXX`, or pin one in a local `CMakeUserPresets.json`.

## Running

With MinGW or Clang-MSYS, executables in the build tree import the toolchain's runtime DLLs (`libstdc++-6.dll` and others) and only start with that toolchain on `PATH`. Every time a chapter links, the build also installs it to `out/install/<preset>/bin/` next to those DLLs, copying only what changed; run it from there under Explorer, RenderDoc or Nsight. If an install was skipped (the installed executable was running) or `out/` was deleted, reinstall everything with:

```bash
cmake --install build/debug
```

Chapters enable the Vulkan validation layer. Set `VKGC_VALIDATION=0` to turn it off (e.g. under RenderDoc or Nsight) or `VKGC_VALIDATION=1` to force it on. Debug object names and command labels stay available in Debug and Development builds either way.

## Project Structure

```
vk-gfx-cookbook/
    assets/                 # Runtime assets (chapter03: rubber duck glTF model)
    cmake/                  # Build modules (dependencies, policies, interfaces, shader compilation)
    config/                 # Template for the generated config.hxx
    shaders/
        chapter01/          # GLSL sources compiled at runtime by chapter01_glslang
        chapter02/          # Slang sources compiled at build time
        chapter03/          # Slang sources compiled at build time
    src/
        chapter01/          # glfw, taskflow, glslang, bc7_compression
        chapter02/          # swapchain, hello_triangle, glm
        chapter03/          # gltf
        common/             # Sources and C++23 modules shared by all chapters
    CMakeLists.txt          # Root build file
    CMakePresets.json       # Configure presets
```

Compiled SPIR-V and other generated artifacts go to `.cache/` (gitignored).

## Target Naming

Each exercise is a self-contained executable: `chapterNN_<topic>` (e.g. `chapter01_glfw`). Debug builds add a `.dbg` suffix to the binary name.

The math tests in `src/common/math/test/` build as standalone executables: `vkgc_math_pack_unpack_test` and `vkgc_math_transforms_test`.

## Dependencies

Only the Vulkan SDK (which also ships Slang) and the Linux system libraries listed under Prerequisites need a manual install. Everything else is fetched automatically via CMake `FetchContent`; most declarations prefer a compatible system package when one is installed.

| Library | Version | Purpose |
|---------|---------|---------|
| Vulkan SDK | 1.4+ | Vulkan headers, loader, and tools |
| Slang | bundled with the Vulkan SDK | Shader compiler; `slangc` compiles `.slang` sources to SPIR-V at build time |
| volk | 1.4.304 | Vulkan function loader |
| VulkanMemoryAllocator | 3.3.0 | GPU memory allocation |
| GLFW | 3.4 | Windowing and input |
| GLM | 1.0.2 | Mathematics |
| Taskflow | 4.0.0 | Parallel task programming |
| sigslot | 1.2.2 | Signals and slots |
| glslang | 16.2.0 | GLSL to SPIR-V compiler library |
| cgltf | 1.15 | glTF 2.0 loading |
| stb | pinned commit | Image loading (`stb_image.h`) and resizing (`stb_image_resize2.h`) |
| KTX-Software | 4.4.2 | BC7 compression (Basis Universal) and KTX texture files |

Additional dependencies will be added as chapters progress (ImGui, Tracy, MeshOptimizer, etc.).

## License

Educational / personal use. Based on the book's code examples.
