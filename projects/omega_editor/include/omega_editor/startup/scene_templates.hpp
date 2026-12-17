#ifndef OMEGA_EDITOR_SCENE_TEMPLATES_HPP
#define OMEGA_EDITOR_SCENE_TEMPLATES_HPP

#include <array>
#include <string_view>

namespace omega_editor
{

enum class SceneTemplateId
{
    Basic,
    Sponza
};

struct SceneTemplate
{
    SceneTemplateId id;
    std::string_view key;
    const char* name;
    const char* description;
    std::string_view model_asset;
};

inline constexpr std::array scene_templates{
    SceneTemplate{.id = SceneTemplateId::Basic,
                  .key = "basic",
                  .name = "Basic Scene",
                  .description = "Atmosphere and sun",
                  .model_asset = {}},
    SceneTemplate{.id = SceneTemplateId::Sponza,
                  .key = "sponza",
                  .name = "Sponza",
                  .description = "Atrium and lighting",
                  .model_asset = "models/sponza_glTF/Sponza.gltf"},
};

inline constexpr const SceneTemplate* find_scene_template(SceneTemplateId id)
{
    for (const auto& scene_template : scene_templates)
    {
        if (scene_template.id == id)
            return &scene_template;
    }

    return nullptr;
}

inline constexpr const SceneTemplate* find_scene_template(std::string_view key)
{
    for (const auto& scene_template : scene_templates)
    {
        if (scene_template.key == key)
            return &scene_template;
    }

    return nullptr;
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_TEMPLATES_HPP
