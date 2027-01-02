#ifndef OMEGA_PBR_GPU_SCENE_HPP
#define OMEGA_PBR_GPU_SCENE_HPP

#include <omega_graphics/gpu_scene/gpu_scene_batches.hpp>
#include <omega_pbr_surface/gpu_scene/pack_pbr_opaque_material.hpp>

#include <vector>

namespace omega
{

struct PbrGpuScene
{
    enum TextureBinding : uint32_t
    {
        MaterialSampler = 0,
        MaterialImages = 1
    };

    GpuSceneGeometryTable geometries;
    GpuSceneInstanceTable instances;

    GpuSceneMaterialTable<GpuMaterialReference> references;
    GpuSceneMaterialTable<GpuOpaqueMaterial> opaque;
    GpuSceneMaterialTable<GpuPbrOpaqueMaterial> pbr;

    GpuSceneTextureTable textures{MaterialImages, 0};

    std::vector<GpuSceneDraw> opaque_draws;
    std::vector<GpuSceneDraw> shadow_draws;
    std::vector<GpuSceneBatch> opaque_batches;
    std::vector<GpuSceneBatch> shadow_batches;
    std::vector<uint32_t> command_instances;

    void build_batches(uint32_t max_draw_indirect_count)
    {
        command_instances.clear();
        build_scene_batches(opaque_draws, opaque_batches, command_instances, max_draw_indirect_count);
        build_scene_batches(shadow_draws, shadow_batches, command_instances, max_draw_indirect_count);
    }

    void add_renderable(const Matrix4& model, const GpuSceneGeometryTable::Entry& geometry,
                        const ResolvedMaterial* surface, const ResolvedMaterial* caster_base)
    {
        if (surface)
        {
            const auto ref = pack_pbr_opaque_reference(*surface, references, opaque, pbr, textures);

            if (ref)
            {
                const auto draw = instances.add(model, geometry, *ref);

                opaque_draws.push_back(draw);

                if (caster_base && caster_base->usable() && caster_base->id == surface->dependencies.front().id)
                {
                    shadow_draws.push_back(draw);
                    return;
                }
            }
        }

        if (caster_base)
        {
            const auto ref = pack_opaque_reference(*caster_base, references, opaque, textures);

            if (ref)
            {
                shadow_draws.push_back(instances.add(model, geometry, *ref));
            }
        }
    }

    void clear()
    {
        command_instances.clear();
        opaque_batches.clear();
        shadow_batches.clear();
        opaque_draws.clear();
        shadow_draws.clear();

        instances.clear();
        geometries.clear();

        references.clear();
        opaque.clear();
        pbr.clear();

        textures.clear();
    }
};

} // namespace omega

#endif // OMEGA_PBR_GPU_SCENE_HPP
