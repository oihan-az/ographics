#ifndef OMEGA_EDITOR_SCENE_TEMPLATE_REGISTRY_HPP
#define OMEGA_EDITOR_SCENE_TEMPLATE_REGISTRY_HPP

#include <omega_editor/scene_template/scene_template.hpp>
#include <omega_project/project_desc.hpp>

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace omega_editor
{

enum class SceneTemplateIcon
{
    Atmosphere,
    Model
};

struct SceneTemplateDesc
{
    std::string key;
    std::string name;
    std::string description;
    SceneTemplateIcon icon = SceneTemplateIcon::Atmosphere;
    omega::ProjectRuntimeConfig default_runtime;
    std::vector<std::string> required_modules;

    // Optional creation defaults owned by the contributing module
    std::function<void(const std::filesystem::path&)> validate_assets;
    omega::PipelineConfigurations initial_configurations;
    std::string opening_camera;
    std::optional<nlohmann::json> initial_budget;
    // Optional line segments in a 24 x 24 icon grid
    std::vector<std::array<float, 4>> icon_lines;
};

struct SceneTemplateRegistration
{
    SceneTemplateDesc desc;
    std::function<std::unique_ptr<SceneTemplate>()> create;
};

class SceneTemplateRegistry
{
  public:
    template <typename T> void register_template(SceneTemplateDesc desc)
    {
        register_template_impl({std::move(desc), []
                                {
                                    return std::make_unique<T>();
                                }});
    }

    void register_module_templates(std::string_view module, void (*register_templates)(SceneTemplateRegistry&));

    const std::vector<SceneTemplateRegistration>& entries() const;
    const SceneTemplateRegistration* find(std::string_view key) const;

    // Registration order defines the launcher order; the first entry is the default
    const SceneTemplateRegistration& default_template() const;

  private:
    void register_template_impl(SceneTemplateRegistration registration);

    std::vector<SceneTemplateRegistration> m_templates;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_TEMPLATE_REGISTRY_HPP
