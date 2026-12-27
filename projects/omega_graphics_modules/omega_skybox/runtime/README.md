# Omega Skybox

Link `omega_skybox::omega_skybox` and include `<omega_skybox/skybox_feature.hpp>`.
Call `og_stage_module_shaders(your_target omega_skybox)` after setting up consumer shaders.

Schedule SkyboxRenderFeature after opaque geometry. Supply a cubemap, RGBA16_FLOAT
color and D32_FLOAT depth at swapchain resolution. The pass loads both attachments,
tests at far depth and leaves depth unchanged. The caller owns cubemap generation
and forwards camera changes through set_camera.
