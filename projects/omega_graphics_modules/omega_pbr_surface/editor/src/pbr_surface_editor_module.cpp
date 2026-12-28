#include <omega_pbr_surface_editor/rendering/register_debug_visualizations.hpp>
#include <omega_pbr_surface_editor/editor_module.hpp>

#include <omega/engine/engine.hpp>
#include <omega_importing/importers/prefab_file_importer.hpp>
#include <omega_importing/model/prefab_importer.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>
#include <imgui.h>
#include <omega_pbr_surface/runtime.hpp>
#include <omega_pbr_surface_editor/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_pbr_surface_editor/asset_authoring/authorers/pbr_opaque_material_authoring.hpp>
#include <omega_pbr_surface_editor/material_editor/register_material_editors.hpp>
#include <omega_pbr_surface_editor/model/materials/pbr_opaque_model_material.hpp>
#include <omega_pbr_surface_editor/rendering/create_preview_pipeline.hpp>
#include <omega_pbr_surface_editor/rendering/register_preview_providers.hpp>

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

bool edit_pbr_surface(omega::PbrOpaqueRenderFeature& feature)
{
    auto s = feature.settings();
    bool changed = ImGui::Checkbox("Specular anti-aliasing", &s.specular_aa);
    ImGui::SetItemTooltip("Increase effective roughness to reduce shimmering highlights.");
    ImGui::BeginDisabled(!s.specular_aa);
    changed |= ImGui::SliderFloat("Normal variation", &s.normal_variance_scale, 0.f, 4.f, "%.2f",
                                  ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("Scales variation measured across neighboring shading normals.");
    changed |= ImGui::SliderFloat("Normal map filtering", &s.mip_variance_scale, 0.f, 4.f, "%.2f",
                                  ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("Scales variance estimated from the length of the filtered normal map sample.");
    ImGui::EndDisabled();
    if (changed)
        feature.set_settings(s);
    return changed;
}

void register_tools(omega::Engine& engine, const EditorRegistrationContext& context)
{
    context.features.register_configurable_feature<omega::PbrOpaqueRenderFeature>(
        "PBR Surface", edit_pbr_surface, [](const omega::PbrOpaqueRenderFeature& f) { return f.settings(); },
        [](omega::PbrOpaqueRenderFeature& f, const omega::PbrSurfaceSettings& s)
        {
            f.set_settings(s);
            return true;
        },
        icons::draw_material_asset);
    register_pbr_surface_component_editors(context.components);
    register_material_editors(context.materials);
    register_pbr_opaque_material_authoring(context.authoring, engine.graphics().assets());
}

void register_previews(RenderedThumbnailCache& cache, omega::Engine& engine)
{
    register_preview_providers(cache, engine.graphics(), engine.prefabs(), engine.component_serializers());
}

} // namespace

EditorModule pbr_surface_editor_module()
{
    static constexpr std::string_view dependencies[] = {"omega.opaque_material", "omega.lights", "omega.shadows"};
    return {.runtime = {"omega.pbr_surface", omega::register_pbr_surface_runtime},
            .register_importers = register_importers,
            .register_tools = register_tools,
            .create_preview_pipeline = create_preview_pipeline,
            .register_previews = register_previews,
            .register_debug_visualizations = register_surface_visualizations,
            .display_name = "PBR Surfaces",
            .dependencies = dependencies};
}

} // namespace omega_editor
