# omega_graphics_modules/omega_pbr/runtime notices

See [Omega copyright](../../../../COPYRIGHT.md) and the [root license](../../../../LICENSE) for original project work.

[Module dependency manifest](vcpkg.json)

- **Declared dependencies** — `directx-dxc` (host tool), `glfw3`, `glm`, `magic-enum`, `nlohmann-json`, `vulkan`
- **Tests** — `gtest`

- [ACES tone mapping](assets/shaders/post_processing/tone_mapping/aces.hlsli) includes Stephen Hill’s fit as published by BakingLab. See [upstream source](https://github.com/TheRealMJP/BakingLab/blob/master/BakingLab/ACES.hlsl) and the [BakingLab MIT notice](licenses/BakingLab-MIT.txt).
- [Integer hashing](assets/shaders/hashing/hash.hlsli) includes the lowbias32 function published by Chris Wellons. See [Hash Prospector](https://github.com/skeeto/hash-prospector) and its [Unlicense](licenses/Hash-Prospector-UNLICENSE.txt).
- [Interleaved gradient noise](assets/shaders/noise/interleaved_gradient_noise.hlsli) uses a method published by [Jorge Jimenez](https://www.iryoku.com/next-generation-post-processing-in-call-of-duty-advanced-warfare/) and a slice offset matching [Demofox’s published offset](https://blog.demofox.org/2022/01/01/interleaved-gradient-noise-a-different-kind-of-low-discrepancy-sequence/).
- [GGX importance sampling](assets/shaders/pbr/importance_sampling.hlsli) matches the implementations in [Karis’s Epic presentation](https://de45xmedrsdbp.cloudfront.net/Resources/files/2013SiggraphPresentationsNotes-26915738.pdf#page=4).
