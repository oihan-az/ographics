#ifndef OMEGA_EDITOR_VK_IMGUI_LAYER_HPP
#define OMEGA_EDITOR_VK_IMGUI_LAYER_HPP

#include <omega_editor/ui/imgui_layer.hpp>
#include <ogfx/render_pass.hpp>

#include <vulkan/vulkan.h>

namespace omega_editor
{

struct ImGuiLayer::Impl
{
    VkSampler image_sampler = VK_NULL_HANDLE;

    // ImGui owns a compatible render pass independently of any editor graph
    std::unique_ptr<ogfx::RenderPass> render_pass;
    ogfx::Format render_pass_format = ogfx::Format::Undefined;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_VK_IMGUI_LAYER_HPP
