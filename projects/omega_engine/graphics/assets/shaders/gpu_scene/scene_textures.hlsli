#ifndef OMEGA_GRAPHICS_GPU_SCENE_SCENE_TEXTURES_HLSLI
#define OMEGA_GRAPHICS_GPU_SCENE_SCENE_TEXTURES_HLSLI

[[vk::binding(0, 1)]] SamplerState scene_material_sampler;
[[vk::binding(1, 1)]] Texture2D<float4> scene_material_images[];

static const uint SCENE_NO_TEXTURE = 0xffffffffu;

struct SceneTextureCoordinates
{
    float2 uv;
    float2 dx;
    float2 dy;
};

SceneTextureCoordinates scene_texture_coordinates(float2 uv)
{
    SceneTextureCoordinates result;
    result.uv = uv;
    result.dx = ddx(uv);
    result.dy = ddy(uv);
    return result;
}

float4 sample_scene_texture(uint texture_index, SceneTextureCoordinates coords, float4 fallback)
{
    [branch]
    if (texture_index == SCENE_NO_TEXTURE)
        return fallback;

    return scene_material_images[NonUniformResourceIndex(texture_index)].SampleGrad(
        scene_material_sampler, coords.uv, coords.dx, coords.dy);
}

#endif // OMEGA_GRAPHICS_GPU_SCENE_SCENE_TEXTURES_HLSLI
