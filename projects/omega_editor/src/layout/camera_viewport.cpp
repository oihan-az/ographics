#include <omega_editor/layout/camera_viewport.hpp>
#include <omega_editor/scene/scene_document.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_graphics/camera/camera.hpp>

#include <algorithm>
#include <cmath>

namespace omega_editor
{

CameraViewport::CameraViewport(omega::ComponentSystem& components, SceneDocument& document)
    : m_components(&components), m_document(&document)
{
}

void CameraViewport::set_world(omega::ComponentSystem& components, SceneDocument& document)
{
    m_components = &components;
    m_document = &document;
    m_preview_camera.reset();
}

void CameraViewport::set_camera(CameraSelection camera)
{
    m_camera = camera;
}

CameraSelection CameraViewport::camera() const
{
    return m_camera;
}

CameraSelection CameraViewport::render_camera() const
{
    return m_preview_camera.value_or(m_camera);
}

void CameraViewport::set_preview_camera(std::optional<CameraSelection> camera)
{
    m_preview_camera = camera;
}

bool CameraViewport::is_internal_camera(omega::Entity entity) const
{
    return m_document->is_excluded(entity);
}

bool CameraViewport::update(const ViewportRect& available, bool allow_auto_aspect_ratio)
{
    const float width = available.size.x;
    const float height = available.size.y;
    if (width <= 0.0f || height <= 0.0f)
    {
        m_rect = {available.position, {0.0f, 0.0f}};
        return false;
    }

    // Adapt the active editor camera to the available space
    if (allow_auto_aspect_ratio && auto_aspect_ratio())
    {
        const float ratio = width / height;
        const bool projection_changed = apply_aspect_ratio(ratio);

        m_rect = available;

        return projection_changed;
    }

    // Preserve the camera projection's aspect ratio
    const float ratio = aspect_ratio(render_camera());

    if (!std::isfinite(ratio) || ratio <= 0.0f)
    {
        m_rect = {available.position, {0.0f, 0.0f}};
        return false;
    }

    const float fitted_width = std::min(width, height * ratio);
    const float fitted_height = fitted_width / ratio;

    m_rect.size = {fitted_width, fitted_height};

    m_rect.position = {available.position.x + (width - fitted_width) * 0.5f,
                       available.position.y + (height - fitted_height) * 0.5f};

    return false;
}

void CameraViewport::set_aspect_ratio(AspectRatioPreset preset, bool record_edit)
{
    const auto it = std::find_if(aspect_ratio_presets.begin(), aspect_ratio_presets.end(),
                                 [preset](const auto& info) { return info.preset == preset; });

    if (it == aspect_ratio_presets.end())
        return;

    apply_aspect_ratio(it->ratio, record_edit);
}

std::optional<AspectRatioPreset> CameraViewport::aspect_ratio_preset() const
{
    constexpr float epsilon = 0.0001f;

    const float ratio = aspect_ratio();
    for (const auto& info : aspect_ratio_presets)
    {
        if (std::abs(ratio - info.ratio) < epsilon)
            return info.preset;
    }

    return std::nullopt;
}

float CameraViewport::aspect_ratio() const
{
    return aspect_ratio(m_camera);
}

float CameraViewport::aspect_ratio(CameraSelection selection) const
{
    switch (selection.type)
    {
    case omega::CameraType::Perspective:
    {
        if (!m_components->has<omega::PerspectiveCamera>(selection.entity))
            break;

        const auto camera = m_components->get<omega::PerspectiveCamera>(selection.entity);

        return camera->proj.aspect_ratio;
    }

    case omega::CameraType::Orthographic:
    {
        if (!m_components->has<omega::OrthogonalCamera>(selection.entity))
            break;

        const auto camera = m_components->get<omega::OrthogonalCamera>(selection.entity);
        const auto& proj = camera->proj;

        const float width = proj.right - proj.left;
        const float height = proj.top - proj.bottom;

        if (std::abs(height) < 0.0001f)
            break;

        return std::abs(width / height);
    }
    }

    return 16.0f / 9.0f;
}

const char* CameraViewport::aspect_ratio_label() const
{
    const auto preset = aspect_ratio_preset();
    if (!preset)
        return "Custom";

    for (const auto& info : aspect_ratio_presets)
    {
        if (info.preset == *preset)
            return info.label;
    }

    return "Custom";
}

void CameraViewport::set_auto_aspect_ratio(bool enabled)
{
    switch (m_camera.type)
    {
    case omega::CameraType::Perspective:
        m_perspective_auto_aspect_ratio = enabled;
        break;

    case omega::CameraType::Orthographic:
        m_orthographic_auto_aspect_ratio = enabled;
        break;
    }
}

bool CameraViewport::auto_aspect_ratio() const
{
    switch (m_camera.type)
    {
    case omega::CameraType::Perspective:
        return m_perspective_auto_aspect_ratio;

    case omega::CameraType::Orthographic:
        return m_orthographic_auto_aspect_ratio;
    }

    return false;
}

void CameraViewport::set_display_mode(ViewportDisplayMode mode)
{
    m_display_mode = mode;
}

ViewportDisplayMode CameraViewport::display_mode() const
{
    return m_display_mode;
}

void CameraViewport::toggle_display_mode(ViewportDisplayMode mode)
{
    m_display_mode = m_display_mode == mode ? ViewportDisplayMode::Workspace : mode;
}

bool CameraViewport::is_workspace() const
{
    return m_display_mode == ViewportDisplayMode::Workspace;
}

bool CameraViewport::is_expanded() const
{
    return m_display_mode == ViewportDisplayMode::Expanded;
}

bool CameraViewport::is_immersive() const
{
    return m_display_mode == ViewportDisplayMode::Immersive;
}

const ViewportRect& CameraViewport::rect() const
{
    return m_rect;
}

bool CameraViewport::apply_aspect_ratio(float ratio, bool record_edit)
{
    if (!std::isfinite(ratio) || ratio <= 0.0f)
        return false;

    constexpr float epsilon = 0.0001f;

    const auto apply_projection = [this, record_edit]<typename TCamera>(TCamera& camera, const auto& projection)
    {
        const auto replay =
            [&components = *m_components, before = camera.proj, after = projection](omega::Entity entity, bool forward)
        {
            auto* target = components.get<TCamera>(entity);
            if (!target || !components.has_requested<TCamera>(entity))
                return false;

            target->proj = forward ? after : before;
            components.mark_dirty<TCamera>(entity);
            return true;
        };

        if (record_edit)
            return m_document->record_entity_edit("Change Camera Aspect Ratio", m_camera.entity, replay,
                                                  SceneDocument::HistoryIcon::Camera);

        return replay(m_camera.entity, true);
    };

    switch (m_camera.type)
    {
    case omega::CameraType::Perspective:
    {
        auto* camera = m_components->get<omega::PerspectiveCamera>(m_camera.entity);

        if (!camera)
            return false;

        if (std::abs(camera->proj.aspect_ratio - ratio) < epsilon)
            return false;

        auto projection = camera->proj;
        projection.aspect_ratio = ratio;
        return apply_projection(*camera, projection);
    }

    case omega::CameraType::Orthographic:
    {
        auto* camera = m_components->get<omega::OrthogonalCamera>(m_camera.entity);
        if (!camera)
            return false;

        auto proj = camera->proj;

        const float width = proj.right - proj.left;
        const float height = proj.top - proj.bottom;
        if (width <= 0.0f || height <= 0.0f)
            return false;

        const float current_ratio = width / height;
        if (std::abs(current_ratio - ratio) < epsilon)
            return false;

        // Preserve the projection center and vertical extent
        const float center_x = (proj.left + proj.right) * 0.5f;
        const float half_width = height * ratio * 0.5f;
        proj.left = center_x - half_width;
        proj.right = center_x + half_width;

        return apply_projection(*camera, proj);
    }
    }

    return false;
}

} // namespace omega_editor
