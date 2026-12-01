#ifndef OMEGA_EDITOR_RENDER_FEATURE_EDITOR_HPP
#define OMEGA_EDITOR_RENDER_FEATURE_EDITOR_HPP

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

    std::function<void(orenderer::IRenderFeature&)> draw;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDER_FEATURE_EDITOR_HPP