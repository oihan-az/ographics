#ifndef OMEGA_EDITOR_MODULE_HPP
#define OMEGA_EDITOR_MODULE_HPP

#include <omega/engine/runtime_module.hpp>
#include <omega_editor/editing_world.hpp>
#include <omega_graphics/pipelines/scene_pipeline.hpp>
#include <omega_graphics/render_view.hpp>
#include <omega_graphics/render_view_pose.hpp>

#include <cstddef>
#include <functional>
#include <span>

struct ImFont;
struct ImGuiContext;

namespace omega
{

class Engine;

namespace importing
{
class AssetFileImporter;
} // namespace importing

} // namespace omega

namespace orenderer
{
class Renderer;
} // namespace orenderer

namespace omega_editor
{

class AssetAuthoringRegistry;
class ComponentEditorRegistry;
class ComponentHighlightRegistry;
class DebugVisualizationRegistry;
class MaterialEditorRegistry;
class PreviewPipeline;
class RenderFeatureEditorRegistry;
class RenderedThumbnailCache;
class SceneTemplateRegistry;

struct EditorRegistrationContext
{
    ComponentEditorRegistry& components;
    ComponentHighlightRegistry& highlights;
    MaterialEditorRegistry& materials;
    RenderFeatureEditorRegistry& features;
    AssetAuthoringRegistry& authoring;
};

using DebugVisualizationRegistration = void (*)(orenderer::RenderPipeline&, DebugVisualizationRegistry&,
                                                const omega::RenderDebugResources&, const omega::ScenePipelineOutput&,
                                                const omega::ScenePipelineDesc&,
                                                const std::function<omega::RenderView()>&,
                                                const std::function<omega::RenderViewPose()>&);

struct PluginUiContext
{
    ImGuiContext* imgui = nullptr;
    void* (*allocate)(std::size_t, void*) = nullptr;
    void (*release)(void*, void*) = nullptr;
    void* user = nullptr;
    ImFont* regular = nullptr;
    ImFont* medium = nullptr;
    ImFont* semibold = nullptr;
};

struct EditorModule
{
    omega::RuntimeModule runtime{};
    std::span<const std::string_view> pipelines;
    void (*register_scene_templates)(SceneTemplateRegistry&) = nullptr;
    void (*register_importers)(omega::Engine&, omega::importing::AssetFileImporter&) = nullptr;
    void (*register_tools)(omega::Engine&, const EditorRegistrationContext&) = nullptr;
    PreviewPipeline& (*create_preview_pipeline)(orenderer::Renderer&, omega::GraphicsSystem&) = nullptr;
    void (*register_previews)(RenderedThumbnailCache&, omega::Engine&) = nullptr;
    DebugVisualizationRegistration register_debug_visualizations = nullptr;
    PreviewEnvironment create_prefab_environment = nullptr;
    void (*bind_ui)(const PluginUiContext&) = nullptr;
    std::string_view display_name;
    std::span<const std::string_view> dependencies;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODULE_HPP
