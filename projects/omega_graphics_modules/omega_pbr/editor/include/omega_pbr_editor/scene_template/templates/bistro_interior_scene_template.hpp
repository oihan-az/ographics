#ifndef OMEGA_EDITOR_BISTRO_INTERIOR_SCENE_TEMPLATE_HPP
#define OMEGA_EDITOR_BISTRO_INTERIOR_SCENE_TEMPLATE_HPP

#include <omega_editor/scene_template/scene_template_registry.hpp>
#include <omega_scene/prefab/prefab_handle.hpp>
#include <omega_importing/asset_file_importer.hpp>

#include <array>
#include <optional>

namespace omega
{
class LoadingContext;
} // namespace omega

namespace omega_editor
{
class BistroInteriorSceneTemplate final : public SceneTemplate
{
  public:
    static SceneTemplateDesc description(const omega::ProjectRuntimeConfig& defaults);
    void add_loading_stages(omega::LoadingSequence& sequence, SceneTemplateContext context) override;
    void instantiate(SceneTemplateContext context) override;

  private:
    void resolve_assets(SceneTemplateContext context);
    void prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading);
    static void create_lights(SceneTemplateContext context);

    std::array<std::optional<omega::importing::PreparedAssetImport>, 1> m_prepared;
    std::array<std::optional<omega::PrefabHandle>, 1> m_prefabs;
};
} // namespace omega_editor

#endif // OMEGA_EDITOR_BISTRO_INTERIOR_SCENE_TEMPLATE_HPP
