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
    std::function<std::function<bool(bool)>(orenderer::IRenderFeature&)> edit_configuration;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDER_FEATURE_EDITOR_HPP
