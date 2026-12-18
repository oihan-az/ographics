#ifndef OMEGA_EDITOR_SPONZA_SCENE_TEMPLATE_HPP
#define OMEGA_EDITOR_SPONZA_SCENE_TEMPLATE_HPP

#include <omega_editor/scene_template/scene_template.hpp>

#include <omega_scene/prefab/prefab_handle.hpp>
#include <omega_importing/asset_file_importer.hpp>

#include <optional>

namespace omega
{

class LoadingContext;

} // namespace omega

namespace omega_editor
{

class SponzaSceneTemplate final : public SceneTemplate
{
  public:
    void add_loading_stages(omega::LoadingSequence& sequence, SceneTemplateContext context) override;
    void instantiate(SceneTemplateContext context) override;

  private:
    void resolve_assets(SceneTemplateContext context);
    void prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading);
    static void create_lights(SceneTemplateContext context);

    std::optional<omega::importing::PreparedAssetImport> m_prepared;
    std::optional<omega::PrefabHandle> m_prefab;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SPONZA_SCENE_TEMPLATE_HPP
