#ifndef OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_TPP
#define OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_TPP

#include <orenderer/render_feature.hpp>

#include <algorithm>
#include <concepts>
#include <type_traits>
#include <utility>

namespace omega_editor
{

template <typename T>
void RenderFeatureEditorRegistry::register_feature(std::string name, std::function<void(T&)> draw, icons::DrawIcon icon)
{
    static_assert(std::is_base_of_v<orenderer::IRenderFeature, T>);

    RenderFeatureEditor editor;

    editor.type = std::type_index(typeid(T));
    editor.name = std::move(name);
    editor.icon = icon;

    editor.draw = [draw = std::move(draw)](orenderer::IRenderFeature& feature)
    {
        if (auto* typed_feature = dynamic_cast<T*>(&feature))
            draw(*typed_feature);
    };

    auto it = std::find_if(m_editors.begin(), m_editors.end(),
                           [&](const RenderFeatureEditor& current) { return current.type == editor.type; });

    if (it != m_editors.end())
        *it = std::move(editor);
    else
        m_editors.push_back(std::move(editor));
}

template <typename T, typename TDraw, typename TRead, typename TApply>
void RenderFeatureEditorRegistry::register_configurable_feature(std::string name, TDraw draw, TRead read, TApply apply,
                                                                icons::DrawIcon icon)
{
    register_feature<T>(std::move(name), draw, icon);
    auto editor = std::find_if(m_editors.begin(), m_editors.end(),
                               [](const RenderFeatureEditor& current) { return current.type == typeid(T); });
    // Only the feature's own flag belongs in the header, never a nested effect's flag
    using Settings = std::remove_cvref_t<std::invoke_result_t<TRead&, T&>>;
    editor->reset_configuration = [read, apply](orenderer::IRenderFeature& feature) -> RenderFeatureEditor::Replay
    {
        auto* typed = dynamic_cast<T*>(&feature);
        if (!typed)
            return {};

        auto before = read(*typed);
        Settings defaults{};
        if constexpr (requires { Settings::defaults(*typed); })
            defaults = Settings::defaults(*typed);
        if (!apply(*typed, defaults))
            return {};

        return [typed, apply, before = std::move(before), after = read(*typed)](bool forward)
        {
            return apply(*typed, forward ? after : before);
        };
    };

    if constexpr (requires(Settings& settings) {
                      { settings.enabled } -> std::same_as<bool&>;
                  })
    {
        editor->is_enabled = [read](const orenderer::IRenderFeature& feature)
        {
            return read(static_cast<const T&>(feature)).enabled;
        };
        editor->set_enabled = [read, apply](orenderer::IRenderFeature& feature,
                                            bool enabled) -> RenderFeatureEditor::Replay
        {
            auto* typed = dynamic_cast<T*>(&feature);
            if (!typed)
                return {};
            auto before = read(*typed);
            if (before.enabled == enabled)
                return {};
            auto after = before;
            after.enabled = enabled;
            if (!apply(*typed, after))
                return {};
            return [typed, apply, before = std::move(before), after = std::move(after)](bool forward)
            {
                return apply(*typed, forward ? after : before);
            };
        };
    }

    editor->edit_configuration = [draw = std::move(draw), read = std::move(read), apply = std::move(apply)](
                                     orenderer::IRenderFeature& feature) -> std::function<bool(bool)>
    {
        auto* typed = dynamic_cast<T*>(&feature);
        if (!typed)
            return {};

        auto before = read(*typed);
        if (!draw(*typed))
            return {};

        return [typed, apply, before = std::move(before), after = read(*typed)](bool forward)
        {
            return apply(*typed, forward ? after : before);
        };
    };
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_TPP
