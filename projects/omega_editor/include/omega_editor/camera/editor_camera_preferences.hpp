#ifndef OMEGA_EDITOR_CAMERA_PREFERENCES_HPP
#define OMEGA_EDITOR_CAMERA_PREFERENCES_HPP

namespace omega_editor
{

struct EditorCameraPreferences
{
    // Movement
    float movement_speed = 5.0f;
    float boost_multiplier = 3.0f;

    // Rotation
    float look_sensitivity = 0.15f;
    float orbit_sensitivity = 0.2f;

    // Translation and zoom
    float pan_sensitivity = 1.0f;
    float dolly_sensitivity = 1.0f;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_CAMERA_PREFERENCES_HPP
