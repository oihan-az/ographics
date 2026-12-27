#ifndef OMEGA_EDITOR_RENDER_FEATURE_EDITOR_HPP
#define OMEGA_EDITOR_RENDER_FEATURE_EDITOR_HPP

#include <omega_editor/icons/icons.hpp>

#include <functional>
#include <string>
#include <typeindex>

namespace orenderer
{

class IRenderFeature;

} // namespace orenderer

namespace omega_editor
{

struct RenderFeatureEditor
{
    std::type_index type{typeid(void)};
    std::string name;

    icons::DrawIcon icon = nullptr;

    std::function<void(orenderer::IRenderFeature&)> draw;
    using Replay = std::function<bool(bool)>;
    std::function<Replay(orenderer::IRenderFeature&)> edit_configuration;
    std::function<Replay(orenderer::IRenderFeature&)> reset_configuration;
    std::function<bool(const orenderer::IRenderFeature&)> is_enabled;
    std::function<Replay(orenderer::IRenderFeature&, bool)> set_enabled;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDER_FEATURE_EDITOR_HPP
