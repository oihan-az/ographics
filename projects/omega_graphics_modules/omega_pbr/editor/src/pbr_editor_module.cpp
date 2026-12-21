#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr_editor/scene_template/default_scene_environment.hpp>

#include <omega/engine/engine.hpp>
#include <omega_importing/importers/prefab_file_importer.hpp>
#include <omega_importing/model/prefab_importer.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega_pbr_editor/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_pbr_editor/asset_authoring/authorers/opaque_material_authoring.hpp>
#include <omega_pbr_editor/asset_authoring/authorers/pbr_opaque_material_authoring.hpp>
#include <omega_pbr_editor/material_editor/register_material_editors.hpp>
#include <omega_pbr_editor/model/materials/pbr_opaque_model_material.hpp>
#include <omega_pbr_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_pbr_editor/rendering/create_preview_pipeline.hpp>
#include <omega_pbr_editor/rendering/register_debug_visualizations.hpp>
#include <omega_pbr_editor/rendering/register_preview_providers.hpp>
#include <omega_pbr_editor/scene_template/register_scene_templates.hpp>

namespace omega_editor
{

void register_pbr_component_editors(ComponentEditorRegistry& registry);
void register_pbr_component_highlights(ComponentHighlightRegistry& registry);

namespace
{

void register_importers(omega::Engine& engine, omega::importing::AssetFileImporter& importer)
{
    using namespace omega::importing;

    register_prefab_file_importer(importer, engine.graphics().assets(), engine.prefabs(),
                                  engine.component_serializers(), read_assimp_pbr_opaque_material,
                                  [](PrefabImporter& adapter)
                                  {
                                      register_pbr_opaque_model_material(adapter.materials());
                                      register_pbr_opaque_model_primitive(adapter.primitives());
                                  });
}

void register_tools(omega::Engine& engine, const EditorRegistrationContext& context)
{
    register_pbr_component_editors(context.components);
    register_pbr_component_highlights(context.highlights);
    register_material_editors(context.materials);
    register_render_feature_editors(context.features, engine.components());
    register_opaque_material_authoring(context.authoring, engine.graphics().assets());
    register_pbr_opaque_material_authoring(context.authoring, engine.graphics().assets());
}

void register_previews(RenderedThumbnailCache& cache, omega::Engine& engine)
{
    register_preview_providers(cache, engine.graphics(), engine.prefabs(), engine.component_serializers());
}

} // namespace

EditorModule pbr_editor_module()
{
    static constexpr std::string_view pipelines[] = {omega::PBR_SCENE_PIPELINE_ID};
    return {.runtime = {omega::PBR_RUNTIME_MODULE_ID, omega::register_pbr_runtime},
            .pipelines = pipelines,
            .register_scene_templates = register_scene_templates,
            .register_importers = register_importers,
            .register_tools = register_tools,
            .create_preview_pipeline = create_preview_pipeline,
            .register_previews = register_previews,
            .register_debug_visualizations = register_debug_visualizations,
            .create_prefab_environment = create_default_scene_environment,
            .display_name = "Physically Based Rendering"};
}

} // namespace omega_editor
