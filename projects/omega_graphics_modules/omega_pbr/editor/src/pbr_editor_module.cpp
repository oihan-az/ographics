#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr_editor/rendering/create_preview_pipeline.hpp>
#include <omega_pbr_editor/rendering/register_preview_providers.hpp>
#include <omega/engine/engine.hpp>
#include <omega_atmosphere/atmosphere/atmosphere_builder.hpp>
#include <omega_ibl/ibl/ibl.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega_pbr_editor/scene_template/default_scene_environment.hpp>
#include <omega_pbr_editor/scene_template/register_scene_templates.hpp>

namespace omega_editor
{

namespace
{

void register_previews(RenderedThumbnailCache& cache, omega::Engine& engine)
{
    register_preview_providers(cache, engine.graphics(), engine.prefabs(), engine.component_serializers());
}

} // namespace

EditorModule pbr_pipeline_editor_module()
{
    static constexpr std::string_view dependencies[] = {
        "omega.lights",        "omega.shadows",      "omega.pbr_surface", omega::AtmosphereBuilder::id,
        omega::IblBuilder::id, "omega.tone_mapping", "omega.dithering",   "omega.volumetric_fog"};
    static constexpr std::string_view pipelines[] = {omega::PBR_SCENE_PIPELINE_ID};
    return {.runtime = {omega::PBR_PIPELINE_MODULE_ID, omega::register_pbr_pipeline_runtime},
            .pipelines = pipelines,
            .register_scene_templates = register_scene_templates,
            .create_preview_pipeline = create_preview_pipeline,
            .register_previews = register_previews,
            .create_prefab_environment = create_default_scene_environment,
            .display_name = "PBR Pipeline",
            .dependencies = dependencies};
}

} // namespace omega_editor
