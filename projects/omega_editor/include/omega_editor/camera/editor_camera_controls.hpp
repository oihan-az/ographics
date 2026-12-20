#ifndef OMEGA_EDITOR_CAMERA_CONTROLS_HPP
#define OMEGA_EDITOR_CAMERA_CONTROLS_HPP

#include <imgui.h>
#include <omega_editor/camera/editor_camera_preferences.hpp>

namespace omega_editor
{

struct EditorCameraControls : EditorCameraPreferences
{
    // Mouse and keyboard bindings
    static constexpr ImGuiMouseButton look_button = ImGuiMouseButton_Right;
    static constexpr ImGuiMouseButton orbit_button = ImGuiMouseButton_Left;
    static constexpr ImGuiMouseButton pan_button = ImGuiMouseButton_Middle;
    static constexpr ImGuiMouseButton dolly_button = ImGuiMouseButton_Right;

    static constexpr ImGuiKey forward = ImGuiKey_W;
    static constexpr ImGuiKey backward = ImGuiKey_S;
    static constexpr ImGuiKey left = ImGuiKey_A;
    static constexpr ImGuiKey right = ImGuiKey_D;
    static constexpr ImGuiKey down = ImGuiKey_Q;
    static constexpr ImGuiKey up = ImGuiKey_E;

    static constexpr ImGuiKey boost = ImGuiKey_LeftShift;
    static constexpr ImGuiKey focus = ImGuiKey_F;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_CAMERA_CONTROLS_HPP
