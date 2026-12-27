# omega_dithering

Link omega_dithering::omega_dithering. See [module dependencies](module.json) and [notices](NOTICE.md).

Pass a swapchain-sized, display-encoded image and its sampled view to `DitheringFeatureDesc`. The compute pass uses interleaved gradient noise from `omega_noise` and writes opaque RGBA8 UNORM. The PBR pipeline supplies this input after tone mapping. Other pipelines can supply any image in the same range and encoding.
