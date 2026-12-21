#include <omega_pbr_editor/pbr_editor_module.hpp>

#include <omega/engine/engine.hpp>
#include <omega_importing/importers/prefab_file_importer.hpp>
#include <omega_importing/model/prefab_importer.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr_editor/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_pbr_editor/asset_authoring/authorers/opaque_material_authoring.hpp>
#include <omega_pbr_editor/asset_authoring/authorers/pbr_opaque_material_authoring.hpp>
#include <omega_pbr_editor/material_editor/register_material_editors.hpp>
#include <omega_pbr_editor/model/materials/pbr_opaque_model_material.hpp>
#include <omega_pbr_editor/rendering/create_preview_pipeline.hpp>
#include <omega_pbr_editor/rendering/register_preview_providers.hpp>

namespace omega_editor
{

void register_pbr_surface_component_editors(ComponentEditorRegistry& registry);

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
    register_pbr_surface_component_editors(context.components);
    register_material_editors(context.materials);
    register_opaque_material_authoring(context.authoring, engine.graphics().assets());
    register_pbr_opaque_material_authoring(context.authoring, engine.graphics().assets());
}

void register_previews(RenderedThumbnailCache& cache, omega::Engine& engine)
{
    register_preview_providers(cache, engine.graphics(), engine.prefabs(), engine.component_serializers());
}

} // namespace

EditorModule pbr_surface_editor_module()
{
    static constexpr std::string_view dependencies[] = {"omega.lights", "omega.shadows"};
    return {.runtime = {"omega.pbr_surface", omega::register_pbr_surface_runtime},
            .register_importers = register_importers,
            .register_tools = register_tools,
            .create_preview_pipeline = create_preview_pipeline,
            .register_previews = register_previews,
            .display_name = "PBR Surfaces",
            .dependencies = dependencies};
}

} // namespace omega_editor
