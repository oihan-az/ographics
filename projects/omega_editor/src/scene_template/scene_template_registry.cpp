#include <omega_editor/scene_template/scene_template_registry.hpp>

#include <algorithm>
#include <stdexcept>

namespace omega_editor
{

void SceneTemplateRegistry::register_template_impl(SceneTemplateRegistration registration)
{
    if (registration.desc.key.empty() || registration.desc.name.empty() || find(registration.desc.key))
        throw std::invalid_argument("Invalid or duplicate scene template: " + registration.desc.key);

    m_templates.push_back(std::move(registration));
}

void SceneTemplateRegistry::register_module_templates(std::string_view module,
                                                      void (*register_templates)(SceneTemplateRegistry&))
{
    SceneTemplateRegistry contributed;
    register_templates(contributed);

    for (auto& entry : contributed.m_templates)
    {
        auto& required = entry.desc.required_modules;
        if (std::ranges::find(required, module) == required.end())
            required.emplace_back(module);

        auto& defaults = entry.desc.default_runtime.modules;
        for (const auto& id : required)
        {
            if (std::ranges::find(defaults, id) == defaults.end())
                defaults.push_back(id);
        }

        register_template_impl(std::move(entry));
    }
}

const std::vector<SceneTemplateRegistration>& SceneTemplateRegistry::entries() const
{
    return m_templates;
}

const SceneTemplateRegistration* SceneTemplateRegistry::find(std::string_view key) const
{
    for (const auto& registration : m_templates)
    {
        if (registration.desc.key == key)
            return &registration;
    }

    return nullptr;
}

const SceneTemplateRegistration& SceneTemplateRegistry::default_template() const
{
    if (m_templates.empty())
        throw std::logic_error("No scene templates have been registered");

    return m_templates.front();
}

} // namespace omega_editor
