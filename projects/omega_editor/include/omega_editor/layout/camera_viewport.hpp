#ifndef OMEGA_EDITOR_CAMERA_VIEWPORT_HPP
#define OMEGA_EDITOR_CAMERA_VIEWPORT_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega_graphics/camera/camera_type.hpp>

#include <imgui.h>

#include <array>
#include <optional>

namespace omega
{

class ComponentSystem;

} // namespace omega

namespace omega_editor
{

class SceneDocument;

enum class AspectRatioPreset
{
    Ratio16To9,
    Ratio16To10,
    Ratio4To3,
    Ratio21To9,
    Ratio32To9,
    Ratio1To1,
    Ratio9To16
};

struct AspectRatioPresetInfo
{
    AspectRatioPreset preset;
    const char* label;
    float ratio;
};

inline constexpr std::array<omega_editor::AspectRatioPresetInfo, 7> aspect_ratio_presets{
    {{omega_editor::AspectRatioPreset::Ratio16To9, "16:9", 16.0f / 9.0f},
     {omega_editor::AspectRatioPreset::Ratio16To10, "16:10", 16.0f / 10.0f},
     {omega_editor::AspectRatioPreset::Ratio4To3, "4:3", 4.0f / 3.0f},
     {omega_editor::AspectRatioPreset::Ratio21To9, "21:9", 21.0f / 9.0f},
     {omega_editor::AspectRatioPreset::Ratio32To9, "32:9", 32.0f / 9.0f},
     {omega_editor::AspectRatioPreset::Ratio1To1, "1:1", 1.0f},
     {omega_editor::AspectRatioPreset::Ratio9To16, "9:16", 9.0f / 16.0f}}};

struct ViewportRect
{
    ImVec2 position{0.0f, 0.0f};
    ImVec2 size{0.0f, 0.0f};
};

struct CameraSelection
{
    omega::Entity entity{};
    omega::CameraType type = omega::CameraType::Perspective;

    bool operator==(const CameraSelection&) const = default;
};

enum class ViewportDisplayMode
{
    Workspace,
    Expanded,
    Immersive
};

class CameraViewport
{
  public:
    CameraViewport(omega::ComponentSystem& components, SceneDocument& document);

    void set_world(omega::ComponentSystem& components, SceneDocument& document);
    void set_camera(CameraSelection camera);
    CameraSelection camera() const;
    CameraSelection render_camera() const;
    void set_preview_camera(std::optional<CameraSelection> camera);
    bool is_internal_camera(omega::Entity entity) const;
    bool update(const ViewportRect& available, bool allow_auto_aspect_ratio);

    void set_aspect_ratio(AspectRatioPreset preset, bool record_edit);
    std::optional<AspectRatioPreset> aspect_ratio_preset() const;
    float aspect_ratio() const;
    const char* aspect_ratio_label() const;

    void set_auto_aspect_ratio(bool enabled);
    bool auto_aspect_ratio() const;

    void set_display_mode(ViewportDisplayMode mode);
    ViewportDisplayMode display_mode() const;

    void toggle_display_mode(ViewportDisplayMode mode);

    bool is_workspace() const;
    bool is_expanded() const;
    bool is_immersive() const;

    const ViewportRect& rect() const;

  private:
    omega::ComponentSystem* m_components;
    SceneDocument* m_document;
    CameraSelection m_camera;
    std::optional<CameraSelection> m_preview_camera;
    float aspect_ratio(CameraSelection camera) const;

    ViewportRect m_rect;
    ViewportDisplayMode m_display_mode = ViewportDisplayMode::Workspace;
    bool apply_aspect_ratio(float ratio, bool record_edit = false);
    bool m_perspective_auto_aspect_ratio = true;
    bool m_orthographic_auto_aspect_ratio = true;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_CAMERA_VIEWPORT_HPP
