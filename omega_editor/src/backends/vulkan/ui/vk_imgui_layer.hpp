#ifndef OMEGA_EDITOR_VK_IMGUI_LAYER_HPP
#define OMEGA_EDITOR_VK_IMGUI_LAYER_HPP

#include <omega_editor/ui/imgui_layer.hpp>

#include <vulkan/vulkan.h>

namespace omega_editor
{

struct ImGuiLayer::Impl
{
    VkSampler image_sampler = VK_NULL_HANDLE;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_VK_IMGUI_LAYER_HPP
