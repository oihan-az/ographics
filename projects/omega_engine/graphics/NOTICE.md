# omega_engine/graphics notices

See [Omega copyright](../../../COPYRIGHT.md) and the [root license](../../../LICENSE) for original project work.

[Module dependency manifest](vcpkg.json)

- **Declared dependencies** — `glfw3`, `glm`, `magic-enum`, `nlohmann-json`, `vulkan`
- **Tests** — `gtest`

Graphics build and test dependencies are declared in this module’s vcpkg manifest. See the [OGFX notice](../../ogfx/NOTICE.md) and [renderer notice](../../orenderer/NOTICE.md).

- [Integer hashing](assets/shaders/hashing/hash.hlsli) includes the lowbias32 function published by Chris Wellons. See [Hash Prospector](https://github.com/skeeto/hash-prospector) and its [Unlicense](licenses/Hash-Prospector-UNLICENSE.txt).
- [Interleaved gradient noise](assets/shaders/noise/interleaved_gradient_noise.hlsli) uses a method published by [Jorge Jimenez](https://www.iryoku.com/next-generation-post-processing-in-call-of-duty-advanced-warfare/) and a slice offset matching [Demofox’s published offset](https://blog.demofox.org/2022/01/01/interleaved-gradient-noise-a-different-kind-of-low-discrepancy-sequence/).
