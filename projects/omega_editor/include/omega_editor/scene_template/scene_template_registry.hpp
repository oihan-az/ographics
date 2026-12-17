#ifndef OMEGA_EDITOR_SCENE_TEMPLATE_REGISTRY_HPP
#define OMEGA_EDITOR_SCENE_TEMPLATE_REGISTRY_HPP

#include <omega_editor/scene_template/scene_template.hpp>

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
