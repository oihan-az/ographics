#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/layout/window_icons.hpp>
#include <omega_editor/panels/recording_panel.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_editor/rendering/editor_pipeline.hpp>

#include <omega/core/filesystem/path.hpp>
#include <oplatform/file_dialog.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/icon_menu.hpp>
#include <omega_editor/widgets/vector_editor.hpp>

#include <ogfx/swapchain.hpp>
#include <omega/engine/engine.hpp>
#include <omega_ecs/component/component_event.hpp>
#include <omega_project/project.hpp>
#include <omega_scene/transform/transform_event.hpp>
#include <omega_scene/name/entity_name.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cfloat>
#include <cstdio>
#include <exception>
#include <utility>
#include <stdexcept>
#include <limits>
#include <vector>

namespace omega_editor
{

namespace
{

bool toolbar_button(const char* id, icons::DrawIcon icon, const char* tooltip, ImGuiCol color = ImGuiCol_Text)
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.0f, 0.0f, 0.0f, 0.0f});
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(color));
    const bool pressed = widgets::icon_button(id, icon, tooltip);
    ImGui::PopStyleColor(2);
    return pressed;
}

void draw_record(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    draw->AddCircleFilled({p.x + size * 0.5f, p.y + size * 0.5f}, size * 0.32f, color);
}

void draw_stop(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    draw->AddRectFilled({p.x + size * 0.23f, p.y + size * 0.23f}, {p.x + size * 0.77f, p.y + size * 0.77f}, color,
                        1.0f);
}

void draw_capture(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    const float inset = size * 0.13f;
    const float arm = size * 0.23f;
    for (const float x : {p.x + inset, p.x + size - inset})
    {
        const float dx = x < p.x + size * 0.5f ? arm : -arm;
        const float top = p.y + inset;
        const float bottom = p.y + size - inset;
        draw->AddLine({x, top}, {x + dx, top}, color, 1.5f);
        draw->AddLine({x, top}, {x, top + arm}, color, 1.5f);
        draw->AddLine({x, bottom}, {x + dx, bottom}, color, 1.5f);
        draw->AddLine({x, bottom}, {x, bottom - arm}, color, 1.5f);
    }
    draw->AddCircleFilled({p.x + size * 0.5f, p.y + size * 0.5f}, size * 0.15f, color);
}

void draw_video(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    const auto at = [p, size](float x, float y)
    {
        return ImVec2{p.x + x * size, p.y + y * size};
    };
    draw->AddRect(at(0.04f, 0.21f), at(0.65f, 0.79f), color, size * 0.10f, 0, 1.4f);
    const ImVec2 lens[]{at(0.65f, 0.41f), at(0.95f, 0.25f), at(0.95f, 0.75f), at(0.65f, 0.59f)};
    draw->AddConvexPolyFilled(lens, IM_ARRAYSIZE(lens), color);
}

void draw_photo(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    const auto at = [p, size](float x, float y)
    {
        return ImVec2{p.x + x * size, p.y + y * size};
    };
    draw->AddRect(at(0.06f, 0.13f), at(0.94f, 0.87f), color, size * 0.09f, 0, 1.4f);
    draw->AddCircleFilled(at(0.32f, 0.36f), size * 0.09f, color);
    draw->AddTriangleFilled(at(0.15f, 0.75f), at(0.36f, 0.53f), at(0.57f, 0.75f), color);
    draw->AddTriangleFilled(at(0.36f, 0.75f), at(0.64f, 0.40f), at(0.86f, 0.75f), color);
}

bool capture_button(const char* id, const char* text, icons::DrawIcon icon, float width, bool selected = false)
{
    const float height = ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.y * 2.0f;
    if (selected)
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
    const bool pressed = ImGui::Button(id, {width, height});
    if (selected)
        ImGui::PopStyleColor();
    if (!ImGui::IsItemVisible())
        return pressed;

    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    const auto label = ImGui::CalcTextSize(text);
    const float size = ImGui::GetFontSize() * 1.15f;
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const bool fits = size + label.x + 2.0f * gap <= max.x - min.x;
    const float x = (min.x + max.x - size - (fits ? gap + label.x : 0.0f)) * 0.5f;
    const float y = (min.y + max.y) * 0.5f;
    auto* draw = ImGui::GetWindowDrawList();
    draw->PushClipRect(min, max, true);
    icon(draw, {x, y - size * 0.5f}, size, ImGui::GetColorU32(ImGuiCol_Text));
    if (fits)
        draw->AddText({x + size + gap, y - label.y * 0.5f}, ImGui::GetColorU32(ImGuiCol_Text), text);
    else if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", text);
    if (selected)
        draw->AddRectFilled({min.x, max.y - 2.0f}, max, ImGui::GetColorU32(ImGuiCol_CheckMark));
    draw->PopClipRect();
    return pressed;
}

void draw_editor_window(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    const float unit = size / 16.0f;
    const auto at = [p, unit](float x, float y)
    {
        return ImVec2{p.x + x * unit, p.y + y * unit};
    };

    auto tint = ImGui::ColorConvertU32ToFloat4(color);
    tint.w *= 0.8f;
    const ImU32 panel = ImGui::ColorConvertFloat4ToU32(tint);

    draw->AddRect(at(1.5f, 2.0f), at(14.5f, 14.0f), color, 1.5f * unit, 0, 1.15f * unit);

    // Mirror the side panels around the open viewport
    draw->AddRectFilled(at(3.25f, 4.0f), at(5.0f, 8.75f), panel, 0.5f * unit);
    draw->AddRectFilled(at(11.0f, 4.0f), at(12.75f, 8.75f), panel, 0.5f * unit);

    // Dock the workspace below all three columns
    draw->AddRectFilled(at(3.25f, 10.0f), at(12.75f, 12.0f), panel, 0.5f * unit);
}

void draw_cursor(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    // Fill one silhouette so the pointer and stem share a single antialiased edge
    const ImVec2 points[] = {
        {p.x + size * 0.22f, p.y + size * 0.08f}, {p.x + size * 0.82f, p.y + size * 0.62f},
        {p.x + size * 0.58f, p.y + size * 0.62f}, {p.x + size * 0.70f, p.y + size * 0.87f},
        {p.x + size * 0.53f, p.y + size * 0.95f}, {p.x + size * 0.40f, p.y + size * 0.69f},
        {p.x + size * 0.22f, p.y + size * 0.85f},
    };

    const ImDrawListFlags flags = draw->Flags;
    draw->Flags |= ImDrawListFlags_AntiAliasedFill;
    draw->AddConcavePolyFilled(points, IM_ARRAYSIZE(points), color);
    draw->Flags = flags;
}

void draw_capture_icon(icons::DrawIcon icon)
{
    const auto cursor = ImGui::GetCursorScreenPos();
    constexpr float size = 16.0f;
    const float row_height = ImGui::GetFrameHeight();
    ImGui::Dummy({size, row_height});
    if (ImGui::IsItemVisible())
        icon(ImGui::GetWindowDrawList(), {cursor.x, cursor.y + (row_height - size) * 0.5f}, size,
             ImGui::GetColorU32(ImGuiCol_TextDisabled));
}

void draw_play(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    draw->AddTriangleFilled({p.x + size * 0.28f, p.y + size * 0.16f}, {p.x + size * 0.82f, p.y + size * 0.50f},
                            {p.x + size * 0.28f, p.y + size * 0.84f}, color);
}

void draw_pause(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    const float top = p.y + size * 0.20f;
    const float bottom = p.y + size * 0.80f;
    draw->AddRectFilled({p.x + size * 0.25f, top}, {p.x + size * 0.42f, bottom}, color);
    draw->AddRectFilled({p.x + size * 0.58f, top}, {p.x + size * 0.75f, bottom}, color);
}

void draw_rewind(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    draw->AddRectFilled({p.x + size * 0.14f, p.y + size * 0.20f}, {p.x + size * 0.25f, p.y + size * 0.80f}, color);
    draw->AddTriangleFilled({p.x + size * 0.32f, p.y + size * 0.50f}, {p.x + size * 0.80f, p.y + size * 0.18f},
                            {p.x + size * 0.80f, p.y + size * 0.82f}, color);
}

void draw_preview(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    const ImVec2 left{p.x + size * 0.06f, p.y + size * 0.50f};
    const ImVec2 right{p.x + size * 0.94f, left.y};
    const float inset = size * 0.23f;
    const float vertical = size * 0.38f;
    draw->AddBezierCubic(left, {left.x + inset, left.y - vertical}, {right.x - inset, right.y - vertical}, right, color,
                         1.4f);
    draw->AddBezierCubic(left, {left.x + inset, left.y + vertical}, {right.x - inset, right.y + vertical}, right, color,
                         1.4f);
    draw->AddCircleFilled({p.x + size * 0.50f, left.y}, size * 0.14f, color);
}

void draw_view_key(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    icons::draw_maximize(draw, p, size * 0.85f, color);
    icons::draw_plus(draw, {p.x + size * 0.38f, p.y + size * 0.38f}, size * 0.62f, color);
}

void draw_camera_key(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    icons::draw_camera(draw, p, size * 0.85f, color);
    icons::draw_plus(draw, {p.x + size * 0.38f, p.y + size * 0.38f}, size * 0.62f, color);
}

[[maybe_unused]] void draw_setup_spinner()
{
    const float size = ImGui::GetFrameHeight();
    ImGui::Dummy({size, size});
    if (!ImGui::IsItemVisible())
        return;

    const auto min = ImGui::GetItemRectMin();
    const ImVec2 center{min.x + size * 0.5f, min.y + size * 0.5f};
    const float radius = size * 0.29f;
    constexpr double turn = 6.283185307179586;
    const auto angle = static_cast<float>(std::fmod(ImGui::GetTime() * turn, turn));

    auto* draw = ImGui::GetWindowDrawList();
    draw->AddCircle(center, radius, ImGui::GetColorU32(ImGuiCol_Border), 24, 1.5f);
    draw->PathArcTo(center, radius, angle, angle + static_cast<float>(turn * 0.70), 22);
    draw->PathStroke(ImGui::GetColorU32(ImGuiCol_CheckMark), 0, 1.5f);
}

[[maybe_unused]] void draw_download(ImDrawList* draw, ImVec2 p, float size, ImU32 color)
{
    const float center = p.x + size * 0.5f;
    const float tip = p.y + size * 0.65f;
    const float shoulder = p.y + size * 0.42f;
    draw->AddLine({center, p.y + size * 0.10f}, {center, tip}, color, 1.5f);
    draw->AddLine({p.x + size * 0.28f, shoulder}, {center, tip}, color, 1.5f);
    draw->AddLine({center, tip}, {p.x + size * 0.72f, shoulder}, color, 1.5f);
    draw->AddLine({p.x + size * 0.18f, p.y + size * 0.86f}, {p.x + size * 0.82f, p.y + size * 0.86f}, color, 1.5f);
}

void capture_property(const char* label, const char* tooltip = nullptr)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    if (tooltip && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        ImGui::SetTooltip("%s", tooltip);
    ImGui::TableNextColumn();
    ImGui::SetNextItemWidth(-1.0f);
}

VideoExtent viewport_extent(const CameraViewport& viewport)
{
    const auto size = viewport.rect().size;
    if (!(size.x >= 1 && size.y >= 1))
        return {};
    return {static_cast<unsigned>(size.x), static_cast<unsigned>(size.y)};
}

struct SizePreset
{
    const char* name;
    VideoExtent size;
};

constexpr SizePreset presets[] = {
    {"HD", {1280, 720}},      {"Full HD", {1920, 1080}}, {"QHD", {2560, 1440}},
    {"4K UHD", {3840, 2160}}, {"Square", {1024, 1024}},  {"Portrait", {1080, 1920}},
};

void scale_indicator(ImVec2 origin, float size, VideoExtent source, VideoExtent content, VideoExtent output,
                     const char* reason)
{
    if (!source.width || !source.height || !content.width || !content.height || source == content)
        return;

    const bool up = content.width > source.width || content.height > source.height;
    const bool down = content.width < source.width || content.height < source.height;
    const bool mixed = up && down;
    auto* draw = ImGui::GetWindowDrawList();
    const auto color = ImGui::GetColorU32(ImGuiCol_CheckMark);
    const auto arrow = [&](float x, float direction)
    {
        const float span = size * (mixed ? 0.13f : 0.22f);
        const ImVec2 tip{origin.x + size * x, origin.y + size * (0.5f - 0.34f * direction)};
        const float base = tip.y + direction * span;
        draw->AddLine({tip.x, origin.y + size * (0.5f + 0.34f * direction)}, tip, color, 1.6f);
        draw->AddLine({tip.x - span, base}, tip, color, 1.6f);
        draw->AddLine({tip.x + span, base}, tip, color, 1.6f);
    };
    if (up)
        arrow(mixed ? 0.28f : 0.5f, 1.0f);
    if (down)
        arrow(mixed ? 0.72f : 0.5f, -1.0f);

    if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(origin, {origin.x + size, origin.y + size}))
    {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 24.0f);
        ImGui::TextUnformatted(mixed ? "Different scaling on each axis" : up ? "Upscaled" : "Downscaled");
        ImGui::Text("Rendered %u x %u   ->   %u x %u", source.width, source.height, content.width, content.height);
        ImGui::TextUnformatted(reason);
        if (output != content)
            ImGui::Text("Padding preserves the aspect ratio inside %u x %u.", output.width, output.height);
        if (up)
            ImGui::TextUnformatted("Upscaling cannot add rendered detail.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void draw_video_size(VideoExtent target, int fps, std::optional<VideoExtent> source, VideoExtent display)
{
    ImGui::TextDisabled("%u \xC3\x97 %u", target.width, target.height);
    if (source)
    {
        const auto content = capture_content_extent(target, display, true);
        if (content != *source)
        {
            ImGui::SameLine();
            const auto size = ImGui::GetFontSize();
            const auto pos = ImGui::GetCursorScreenPos();
            ImGui::Dummy({size, size});
            scale_indicator(pos, size, *source, content, target, "The selected size differs from the rendered frame.");
        }
    }
    ImGui::SameLine();
    ImGui::TextDisabled("|  %d fps", fps);
}

std::string camera_label(CameraSelection camera, const omega::ComponentSystem& components)
{
    const char* type = camera.type == omega::CameraType::Perspective ? "Perspective" : "Orthographic";
    return omega::entity_display_name(camera.entity, components) + " (" + type + ")";
}

} // namespace

RecordingPanel::RecordingPanel(omega::Engine& engine, SceneDocument& document, const CameraViewport& viewport,
                               const omega::Entity& editor_camera)
    : m_source(RecordingSource::Viewport),
      m_engine(engine),
      m_document(document),
      m_viewport(viewport),
      m_editor_camera(editor_camera)
{
}

RecordingPanel::~RecordingPanel()
{
    m_document.forget_recording_history();
    if (m_preview_entity.is_valid())
        m_engine.entities().destroy_entity(m_preview_entity);
}

const char* RecordingPanel::title() const
{
    return "Capture";
}

void RecordingPanel::initialize()
{
    m_preview_entity = m_engine.entities().create_entity();
    m_document.exclude(m_preview_entity);

    auto& components = m_engine.components();
    components.add(m_preview_entity, omega::Transform{});
    components.add(m_preview_entity, omega::PerspectiveCamera{});
    components.add(m_preview_entity, omega::OrthogonalCamera{});
}

void RecordingPanel::begin_frame(bool scene_mode, bool input_blocked, EditorPipeline* pipeline)
{
    m_frame_pipeline = pipeline;
    m_preview_changed = false;
    if (m_viewport.render_camera().entity != m_preview_entity)
        m_preview_source.reset();
    if (m_image_save.valid() && m_image_save.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
    {
        try
        {
            m_image_status = "Saved " + omega::path_to_utf8(m_image_save.get());
        }
        catch (const std::exception& error)
        {
            m_image_status = error.what();
        }
    }

    m_drawn = false;
    m_scene_mode = scene_mode;
    m_input_blocked = input_blocked;

    if (!scene_mode)
    {
        m_camera_override.reset();
        if (m_source == RecordingSource::Scene)
            m_source = RecordingSource::Viewport;
        return;
    }

    if (m_camera_override && !valid_camera(*m_camera_override))
        m_camera_override.reset();

    std::filesystem::path next;
    if (const auto* project = m_engine.projects().active_project(); project && m_document.path())
    {
        const auto relative = m_document.path()->lexically_relative("Scenes");
        next = project->settings_directory() / "Recordings" / relative;
        next += ".recording.json";
    }

    if (next != m_track_path)
    {
        m_document.forget_recording_history();
        m_track_path = std::move(next);
        if (m_track_path.empty() && m_source == RecordingSource::Scene)
            m_source = RecordingSource::Viewport;
        load_track();
    }
}

void RecordingPanel::load_track()
{
    stop_preview();
    m_export.reset();
    m_export_status.clear();
    m_drag_start.reset();
    m_pose_draft.reset();
    m_track = {};
    m_selected_key.reset();
    m_playhead = 0.0f;
    m_error.clear();
    m_load_failed = false;

    try
    {
        if (!m_track_path.empty() && std::filesystem::exists(m_track_path))
            m_track = CameraTrack::load(m_track_path);
    }
    catch (const std::exception& error)
    {
        m_load_failed = true;
        m_error = error.what();
    }
    m_export_range = {0.0f, m_track.duration};
}

bool RecordingPanel::commit_edit(const char* label, CameraTrack next)
{
    try
    {
        const bool applied =
            m_document.record_recording_edit(label,
                                             [this, before = m_track, after = std::move(next)](bool forward)
                                             {
                                                 apply_track(forward ? after : before);
                                                 return true;
                                             });
        m_error = applied ? "" : "Wait for the current scene edit to finish";
        return applied;
    }
    catch (const std::exception& error)
    {
        m_error = error.what();
        return false;
    }
}

void RecordingPanel::apply_track(const CameraTrack& track)
{
    CameraTrack next = track;
    next.save(m_track_path);
    if (m_export)
    {
        m_export.reset();
        m_export_status = "Export canceled because the camera track changed";
    }
    if (m_export_range[1] == m_track.duration)
        m_export_range[1] = next.duration;
    cancel_key_drag();
    m_pose_draft.reset();
    m_track = std::move(next);
    m_playhead = std::clamp(m_playhead, 0.0f, m_track.duration);
    if (m_selected_key && std::ranges::find(m_track.keys, *m_selected_key, &CameraKey::time) == m_track.keys.end())
        m_selected_key.reset();
}

std::optional<CameraSelection> RecordingPanel::recording_camera() const
{
    omega::Entity entity = m_editor_camera;
    if (!m_track.use_editor_camera)
    {
        if (m_track.camera_id.empty())
            return std::nullopt;

        const auto& members = m_document.scene().entities();
        const auto entry =
            std::ranges::find_if(members, [this](const auto& member) { return member.second == m_track.camera_id; });
        if (entry == members.end())
            return std::nullopt;
        entity = entry->first;
    }

    const CameraSelection camera{entity, m_track.camera_type};
    if (!valid_camera(camera))
        return std::nullopt;
    return camera;
}

bool RecordingPanel::valid_camera(CameraSelection camera) const
{
    if (!m_engine.entities().is_alive(camera.entity))
        return false;
    const auto& components = m_engine.components();
    return camera.type == omega::CameraType::Perspective ? components.has<omega::PerspectiveCamera>(camera.entity)
                                                         : components.has<omega::OrthogonalCamera>(camera.entity);
}

void RecordingPanel::draw_camera_picker(std::optional<CameraSelection> camera)
{
    const auto& components = m_engine.components();
    const bool timeline = m_source == RecordingSource::Scene;
    const std::string label = camera                      ? camera_label(*camera, components)
                              : !timeline                 ? "Current view"
                              : m_track.camera_id.empty() ? "Select camera"
                                                          : "Camera missing";
    draw_capture_icon(icons::draw_camera);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1.0f);
    if (!ImGui::BeginCombo("##RecordingCamera", label.c_str()))
        return;

    if (!timeline && ImGui::Selectable("Current view", !camera))
        m_camera_override.reset();

    const auto draw_choice = [&](CameraSelection candidate)
    {
        const auto entity = candidate.entity;
        const bool selected = camera == candidate;
        ImGui::PushID(static_cast<int>(entity.index));
        ImGui::PushID(static_cast<int>(candidate.type));
        const auto name = camera_label(candidate, components);
        if (ImGui::Selectable(name.c_str(), selected) && !selected)
        {
            if (!timeline)
                m_camera_override = candidate;
            else
            {
                CameraTrack next = m_track;
                next.use_editor_camera = entity == m_editor_camera;
                next.camera_id.clear();
                if (!next.use_editor_camera)
                {
                    m_document.synchronize();
                    next.camera_id = m_document.scene().entities().at(entity);
                }
                next.camera_type = candidate.type;
                commit_edit("Choose Recording Camera", std::move(next));
            }
        }
        if (selected)
            ImGui::SetItemDefaultFocus();
        ImGui::PopID();
        ImGui::PopID();
    };

    if (m_engine.entities().is_alive(m_editor_camera))
    {
        draw_choice({m_editor_camera, omega::CameraType::Perspective});
        draw_choice({m_editor_camera, omega::CameraType::Orthographic});
    }

    const auto draw_cameras = [&](const auto& entities, omega::CameraType type)
    {
        for (const auto entity : entities)
        {
            if (!m_document.is_excluded(entity) && m_engine.entities().is_alive(entity))
                draw_choice({entity, type});
        }
    };

    draw_cameras(components.entities_with<omega::PerspectiveCamera>(), omega::CameraType::Perspective);
    draw_cameras(components.entities_with<omega::OrthogonalCamera>(), omega::CameraType::Orthographic);
    ImGui::EndCombo();
}

void RecordingPanel::draw_timeline()
{
    const float width = ImGui::GetContentRegionAvail().x;
    if (width <= 20.0f)
        return;

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size{width, ImGui::GetFrameHeight() + 16.0f};
    const float left = origin.x + 8.0f;
    const float right = origin.x + size.x - 8.0f;
    const float lane_y = origin.y + size.y - 11.0f;
    const auto time_x = [&](float time)
    {
        return left + (right - left) * time / m_track.duration;
    };

    ImGui::InvisibleButton("##CameraTimeline", size);
    const auto mouse = ImGui::GetIO().MousePos;
    const bool active = ImGui::IsItemActive();
    const float pointer_time = std::clamp((mouse.x - left) / (right - left), 0.0f, 1.0f) * m_track.duration;

    if (ImGui::IsItemActivated())
    {
        m_playing = false;
        m_selected_key.reset();
        m_pose_draft.reset();
        float closest = 8.0f;
        if (std::abs(mouse.y - lane_y) <= 8.0f)
        {
            for (const auto& key : m_track.keys)
            {
                const float distance = std::abs(time_x(key.time) - mouse.x);
                if (distance < closest)
                {
                    m_selected_key = key.time;
                    closest = distance;
                }
            }
        }
        m_drag_start = m_selected_key;
        m_playhead = m_selected_key.value_or(pointer_time);
    }
    else if (m_drag_start)
    {
        const float start = *m_drag_start;
        if (m_input_blocked)
        {
            cancel_key_drag();
        }
        else if (active || ImGui::IsItemDeactivated())
        {
            const float dx = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x;
            const float candidate = std::clamp(start + dx * m_track.duration / (right - left), 0.0f, m_track.duration);
            if (dx != 0.0f && std::isfinite(candidate) &&
                std::ranges::find(m_track.keys, candidate, &CameraKey::time) == m_track.keys.end())
                m_playhead = candidate;
            else if (candidate == start)
                m_playhead = start;

            if (!active)
            {
                const float destination = m_playhead;
                cancel_key_drag();
                if (destination != start && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
                {
                    CameraTrack next = m_track;
                    auto key = std::ranges::find(next.keys, start, &CameraKey::time);
                    key->time = destination;
                    std::ranges::sort(next.keys, {}, &CameraKey::time);
                    if (commit_edit("Move Camera Key", std::move(next)))
                    {
                        m_selected_key = destination;
                        m_playhead = destination;
                    }
                }
            }
        }
        else
        {
            cancel_key_drag();
        }
    }
    else if (active && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
    {
        m_playhead = pointer_time;
    }

    auto* draw = ImGui::GetWindowDrawList();
    const auto line = ImGui::GetColorU32(ImGuiCol_Border);
    const auto text = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const auto accent = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);
    const auto foreground = ImGui::GetColorU32(ImGuiCol_Text);
    draw->AddRectFilled(origin, {origin.x + size.x, origin.y + size.y}, ImGui::GetColorU32(ImGuiCol_FrameBg), 4.0f);

    draw->AddLine({left, lane_y}, {right, lane_y}, line);
    const int tick_count = width >= 300.0f ? 5 : 2;
    for (int tick = 0; tick < tick_count; ++tick)
    {
        const float fraction = static_cast<float>(tick) / static_cast<float>(tick_count - 1);
        const float x = left + fraction * (right - left);
        char label[32];
        std::snprintf(label, sizeof(label), "%.2f s", fraction * m_track.duration);
        const float label_width = ImGui::CalcTextSize(label).x;
        const float text_x = std::clamp(x - label_width * 0.5f, left, std::max(left, right - label_width));
        draw->AddText({text_x, origin.y + 3.0f}, text, label);
        draw->AddLine({x, lane_y - 4.0f}, {x, lane_y + 4.0f}, line);
    }

    for (const auto& key : m_track.keys)
    {
        const float x = time_x(m_drag_start == key.time ? m_playhead : key.time);
        const bool selected = m_selected_key == key.time;
        const float radius = selected ? 5.0f : 4.0f;
        draw->AddQuadFilled({x - radius, lane_y}, {x, lane_y - radius}, {x + radius, lane_y}, {x, lane_y + radius},
                            selected ? accent : foreground);
    }

    const float x = time_x(m_playhead);
    draw->AddLine({x, origin.y + 2.0f}, {x, origin.y + size.y - 2.0f}, accent, 2.0f);
}

void RecordingPanel::add_key(CameraSelection camera)
{
    const auto world = m_engine.transforms().get_world_matrix(camera.entity);
    omega::Vector3 scale;
    omega::Vector3 skew;
    omega::Vector4 perspective;
    CameraPose pose;
    if (!omega::decompose(world, scale, pose.rotation, pose.position, skew, perspective))
    {
        m_error = "The camera world transform cannot be decomposed";
        return;
    }
    pose.rotation = omega::normalize(pose.rotation);

    CameraTrack next = m_track;
    const auto key = std::ranges::lower_bound(next.keys, m_playhead, {}, &CameraKey::time);
    if (key != next.keys.end() && key->time == m_playhead)
        key->pose = pose;
    else
        next.keys.insert(key, {m_playhead, pose});

    if (commit_edit("Set Camera Key", std::move(next)))
        m_selected_key = m_playhead;
}

void RecordingPanel::draw_key_editor()
{
    const auto key =
        m_selected_key ? std::ranges::find(m_track.keys, *m_selected_key, &CameraKey::time) : m_track.keys.end();
    if (key == m_track.keys.end())
        return;

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Selected Key");
    ImGui::SameLine();
    const bool can_edit = !m_drag_start && !m_input_blocked;
    ImGui::BeginDisabled(!can_edit);
    const bool remove_button = toolbar_button("##DeleteKey", icons::draw_delete, "Delete selected key (Delete)");
    ImGui::Separator();

    CameraKey edited = *key;
    edited.pose = m_pose_draft.value_or(key->pose);
    if (m_drag_start)
        edited.time = m_playhead;

    ImGui::SetNextItemWidth(100.0f);
    const bool time_changed =
        ImGui::InputFloat("Key time", &edited.time, 0.0f, 0.0f, "%.3f s", ImGuiInputTextFlags_EnterReturnsTrue);

    bool pose_active = false;
    widgets::VectorEditorOptions options{};
    options.active = &pose_active;
    options.reset_values = std::array<float, 4>{};
    const bool position_changed = widgets::edit_vec3("World position", edited.pose.position, options);
    auto degrees = glm::degrees(omega::euler_angles(edited.pose.rotation));
    const bool rotation_changed = widgets::edit_vec3("World rotation (deg)", degrees, options);
    if (rotation_changed)
        edited.pose.rotation = omega::normalize(omega::Quaternion(glm::radians(degrees)));

    ImGui::EndDisabled();
    if (!can_edit)
        return;

    const bool remove = remove_button || (ImGui::IsWindowFocused() && !ImGui::IsAnyItemActive() &&
                                          !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Delete, false));
    if (!remove && pose_active)
    {
        if (position_changed || rotation_changed)
            m_pose_draft = edited.pose;
        return;
    }
    const bool pose_changed =
        std::exchange(m_pose_draft, std::nullopt).has_value() || position_changed || rotation_changed;
    if (!remove && !time_changed && !pose_changed)
        return;

    const bool moving_key = time_changed && edited.time != key->time;

    CameraTrack next = m_track;
    next.keys.erase(next.keys.begin() + (key - m_track.keys.begin()));
    if (!remove)
    {
        next.keys.push_back(edited);
        if (std::isfinite(edited.time))
            std::ranges::sort(next.keys, {}, &CameraKey::time);
    }

    if (commit_edit(remove ? "Delete Camera Key" : "Edit Camera Key", std::move(next)) && !remove)
    {
        m_selected_key = edited.time;
        if (moving_key)
            m_playhead = edited.time;
    }
}

void RecordingPanel::render()
{
    ImGui::PushID("Capture");
    m_drawn = true;
    const bool busy = m_export || m_live || m_image || m_image_save.valid();
    ImGui::BeginDisabled(busy);
    draw_capture_picker();
    const bool timeline = m_source == RecordingSource::Scene;
    const float available = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x;
    const float width = std::max(1.0f, std::floor(available * 0.5f));
    const bool video = capture_button("##VideoMode", "Video", draw_video, width, !m_image_mode);
    ImGui::SameLine();
    const bool image = capture_button("##ImageMode", "Image", draw_photo, -1.0f, m_image_mode);
    if (video)
        m_image_mode = false;
    if (image)
    {
        m_image_mode = true;
        m_playing = false;
    }
    ImGui::EndDisabled();
    ImGui::Spacing();

    if (timeline && m_load_failed)
    {
        ImGui::TextWrapped("Could not load camera track. %s", m_error.c_str());
        if (toolbar_button("##Reload", icons::draw_reset, "Reload camera track"))
            load_track();
    }
    else
    {
        if (timeline && !busy)
        {
            if (m_image_mode)
            {
                ImGui::SetNextItemWidth(-1.0f);
                ImGui::SliderFloat("##StillTime", &m_playhead, 0.0f, m_track.duration, "Playhead  %.3f s",
                                   ImGuiSliderFlags_AlwaysClamp);
            }
            else
                draw_track_controls();
            if (!m_error.empty())
                ImGui::TextWrapped("%s", m_error.c_str());
        }
        draw_export();
    }
    ImGui::PopID();
}

void RecordingPanel::draw_track_controls()
{
    ImGui::SeparatorText("Timeline");
    const auto camera = recording_camera();
    const bool has_keys = !m_track.keys.empty();

    if (m_playing && !m_input_blocked)
    {
        m_playhead = std::min(m_playhead + ImGui::GetIO().DeltaTime, m_track.duration);
        m_playing = m_playhead < m_track.duration;
    }

    ImGui::BeginDisabled(!camera || !has_keys);
    if (toolbar_button("##PlayPause", m_playing ? draw_pause : draw_play, m_playing ? "Pause" : "Play",
                       m_playing ? ImGuiCol_CheckMark : ImGuiCol_Text))
    {
        m_playing = !m_playing;
        m_preview = true;
        if (m_playing && m_playhead >= m_track.duration)
            m_playhead = 0.0f;
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (toolbar_button("##Rewind", draw_rewind, "Rewind to start"))
    {
        m_playhead = 0.0f;
        m_playing = false;
    }

    ImGui::SameLine();
    ImGui::BeginDisabled(!camera || !has_keys);
    if (toolbar_button("##Preview", draw_preview, m_preview ? "Disable camera preview" : "Enable camera preview",
                       m_preview ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled))
    {
        m_preview = !m_preview;
        if (!m_preview)
            m_playing = false;
    }
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemSpacing.x * 2.0f);
    ImGui::BeginDisabled(!camera || m_preview);
    if (toolbar_button("##KeyFromView", draw_view_key,
                       m_preview ? "Turn off preview to add a key from the viewport"
                                 : "Add key from viewport at playhead"))
        add_key(m_viewport.camera());
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!camera);
    if (toolbar_button("##KeyFromCamera", draw_camera_key, "Add key from selected camera at playhead"))
        add_key(*camera);
    ImGui::EndDisabled();

    draw_timeline();

    const bool inline_timing = ImGui::GetContentRegionAvail().x >= 290.0f;
    ImGui::BeginDisabled(m_drag_start.has_value());
    ImGui::SetNextItemWidth(85.0f);
    float playhead = m_playhead;
    if (ImGui::InputFloat("Playhead", &playhead, 0.0f, 0.0f, "%.3f s", ImGuiInputTextFlags_EnterReturnsTrue) &&
        std::isfinite(playhead))
    {
        m_playhead = std::clamp(playhead, 0.0f, m_track.duration);
        m_playing = false;
    }
    if (inline_timing)
        ImGui::SameLine();
    ImGui::SetNextItemWidth(85.0f);
    float duration = m_track.duration;
    if (ImGui::InputFloat("Duration", &duration, 0.0f, 0.0f, "%.3f s", ImGuiInputTextFlags_EnterReturnsTrue))
    {
        CameraTrack next = m_track;
        next.duration = duration;
        commit_edit("Set Recording Duration", std::move(next));
    }
    ImGui::EndDisabled();

    ImGui::Spacing();
    draw_key_editor();
}

void RecordingPanel::draw_export()
{
    ImGui::SeparatorText("Output");
    if (m_image || m_image_save.valid())
    {
        draw_setup_spinner();
        ImGui::SameLine();
        ImGui::TextUnformatted("Saving image");
        return;
    }

    if (m_live)
    {
        draw_live_status();
        return;
    }

    if (m_export)
    {
        const auto& job = *m_export;
        if (toolbar_button("##CancelExport", icons::draw_close, "Cancel video export"))
        {
            m_export.reset();
            m_export_status = "Export canceled";
            return;
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("Exporting %s", selected_format().label);

        const auto filename = omega::path_to_utf8(job.destination.filename());
        ImGui::TextWrapped("%s", filename.c_str());
        draw_video_size(job.output_extent, job.fps, job.source_extent, {});

        char progress[64];
        std::snprintf(progress, sizeof(progress), "%u / %u frames", job.frame, job.frame_count);
        ImGui::ProgressBar(static_cast<float>(job.frame) / static_cast<float>(job.frame_count),
                           {-1.0f, ImGui::GetFrameHeight()}, progress);
        return;
    }

    if (draw_ffmpeg_controls())
    {
        ImGui::Spacing();
        draw_export_settings();
    }

    const auto& status = m_image_mode ? m_image_status : m_export_status;
    if (!status.empty())
    {
        ImGui::Spacing();
        ImGui::TextWrapped("%s", status.c_str());
    }
}

bool RecordingPanel::draw_ffmpeg_controls()
{
    m_ffmpeg.update();
#ifdef _WIN32
    if (m_ffmpeg.busy())
    {
        if (toolbar_button("##CancelFfmpegSetup", icons::draw_close, "Cancel FFmpeg setup"))
            m_ffmpeg.cancel();
        ImGui::SameLine();
        draw_setup_spinner();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextWrapped("%s", m_ffmpeg.status().c_str());
        return false;
    }

    const bool ready = !m_ffmpeg.executable().empty();
    if (!ready || !m_ffmpeg.supports(selected_format().encoder))
    {
        if (toolbar_button("##InstallFfmpeg", draw_download,
                           "Install the Gyan FFmpeg 9.1 Essentials build (GPL, 114 MB)"))
            m_ffmpeg.install();
        ImGui::SameLine();
    }
    ImGui::BeginDisabled(m_ffmpeg.busy() || !oplatform::file_dialogs_supported());
    if (toolbar_button("##LocateFfmpeg", icons::draw_open_folder, "Locate ffmpeg.exe"))
    {
        const oplatform::FileDialogDesc dialog{.title = "Locate ffmpeg.exe",
                                               .initial_directory = m_ffmpeg.executable().parent_path(),
                                               .filters = {{"FFmpeg executable", "*.exe"}}};
        if (const auto path = oplatform::show_file_dialog(m_engine.platform().window(), dialog))
            m_ffmpeg.locate(*path);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(ready ? "FFmpeg ready" : "FFmpeg setup");
    if (ready && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        ImGui::SetTooltip("%s", omega::path_to_utf8(m_ffmpeg.executable()).c_str());

    if (!m_ffmpeg.status().empty())
        ImGui::TextWrapped("%s", m_ffmpeg.status().c_str());

    return ready && !m_ffmpeg.busy();
#else
    ImGui::TextDisabled("%s", m_ffmpeg.status().c_str());
    return false;
#endif // _WIN32
}

void RecordingPanel::draw_capture_picker()
{
    if (!ImGui::BeginTable("##CaptureSource", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX))
        return;
    ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
    capture_property("Source");
    const bool editor = m_source == RecordingSource::Editor;
    const bool timeline = m_source == RecordingSource::Scene;
    draw_capture_icon(editor ? draw_editor_window : timeline ? icons::draw_camera : draw_capture);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##Source", editor ? "Editor" : timeline ? "Camera timeline" : "Viewport"))
    {
        const auto previous = m_source;
        if (widgets::icon_menu_item("Viewport", draw_capture))
            m_source = RecordingSource::Viewport;
        if (widgets::icon_menu_item("Editor", draw_editor_window))
            m_source = RecordingSource::Editor;
        const bool available = m_scene_mode && !m_track_path.empty();
        if (widgets::icon_menu_item("Camera timeline", icons::draw_camera, available))
            m_source = RecordingSource::Scene;
        if (!available && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Open a saved scene to use its camera timeline");
        if (previous != m_source)
        {
            stop_preview();
            cancel_key_drag();
            m_pose_draft.reset();
            m_image_status.clear();
            m_export_status.clear();
        }
        ImGui::EndCombo();
    }
    capture_property("Camera");
    if (m_scene_mode && !(m_source == RecordingSource::Scene && m_load_failed))
        draw_camera_picker(m_source == RecordingSource::Scene ? recording_camera() : m_camera_override);
    else
        ImGui::TextDisabled("Current view");
    ImGui::EndTable();
}

const CaptureFormat& RecordingPanel::selected_format() const
{
    return m_image_mode ? image_formats[m_image_format] : video_formats[m_video_format];
}

std::string RecordingPanel::default_filename() const
{
    const char* stem = m_source == RecordingSource::Editor  ? (m_image_mode ? "editor" : "editor-walkthrough")
                       : m_source == RecordingSource::Scene ? "camera-track"
                                                            : "viewport";
    return std::string(stem) + selected_format().extension;
}

void RecordingPanel::set_output_path(const std::filesystem::path& path)
{
    auto& buffer = m_image_mode ? m_image_path : m_export_path;
    const auto text = omega::path_to_utf8(path);
    if (text.size() >= buffer.size())
        throw std::invalid_argument("The selected output path is too long");
    std::ranges::copy(text, buffer.begin());
    buffer[text.size()] = '\0';
}

void RecordingPanel::draw_output_fields()
{
    auto& status = m_image_mode ? m_image_status : m_export_status;
    capture_property("Format");
    if (ImGui::BeginCombo("##Format", selected_format().label))
    {
        auto& index = m_image_mode ? m_image_format : m_video_format;
        const std::span<const CaptureFormat> formats = m_image_mode ? std::span<const CaptureFormat>(image_formats)
                                                                    : std::span<const CaptureFormat>(video_formats);
        for (std::size_t i = 0; i < formats.size(); ++i)
        {
            if (ImGui::Selectable(formats[i].label, i == index) && i != index)
            {
                try
                {
                    const auto& buffer = m_image_mode ? m_image_path : m_export_path;
                    auto path = omega::path_from_utf8(buffer.data());
                    if (path.has_filename() && capture_format(path))
                        set_output_path(path.replace_extension(formats[i].extension));
                    index = i;
                    status.clear();
                }
                catch (const std::exception& error)
                {
                    status = error.what();
                }
            }
            if (i == index)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    capture_property("Output", "Relative paths are saved in the project folder");
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float browse_width = ImGui::GetFrameHeight() + spacing;
    ImGui::SetNextItemWidth(std::max(1.0f, ImGui::GetContentRegionAvail().x - browse_width));
    auto& path = m_image_mode ? m_image_path : m_export_path;
    if (ImGui::InputTextWithHint("##OutputPath", default_filename().c_str(), path.data(), path.size()))
        status.clear();
    ImGui::SameLine();
    ImGui::BeginDisabled(!oplatform::file_dialogs_supported());
    if (toolbar_button("##OutputDirectory", icons::draw_open_folder, "Choose output folder"))
        choose_export_directory();
    ImGui::EndDisabled();
}

RecordingPanel::SizeChoice& RecordingPanel::size_choice()
{
    return (m_image_mode ? m_image_sizes : m_video_sizes)[static_cast<std::size_t>(m_source)];
}

const RecordingPanel::SizeChoice& RecordingPanel::size_choice() const
{
    return (m_image_mode ? m_image_sizes : m_video_sizes)[static_cast<std::size_t>(m_source)];
}

bool RecordingPanel::use_viewport() const
{
    return m_source == RecordingSource::Viewport && size_choice().viewport;
}

bool RecordingPanel::native_size() const
{
    return !size_choice().preset.width && !use_viewport();
}

VideoExtent RecordingPanel::render_extent() const
{
    if (m_source != RecordingSource::Editor && m_frame_pipeline)
        return m_frame_pipeline->recording_extent(m_engine.graphics(), m_source);
    const auto& swapchain = m_engine.graphics().swapchain();
    return {swapchain.width(), swapchain.height()};
}

VideoExtent RecordingPanel::output_extent() const
{
    if (size_choice().preset.width)
        return size_choice().preset;
    if (use_viewport())
        return viewport_extent(m_viewport);
    const auto& swapchain = m_engine.graphics().swapchain();
    return {swapchain.width(), swapchain.height()};
}

VideoExtent RecordingPanel::display_extent(VideoExtent buffer) const
{
    if (m_source == RecordingSource::Scene)
        return {};
    if (m_source == RecordingSource::Editor || native_size())
        return buffer;
    return viewport_extent(m_viewport);
}

void RecordingPanel::fit_native_viewport(ViewportRect& available) const
{
    const bool recording = m_live && m_live->state == LiveState::Recording;
    if ((!recording && (!m_drawn || m_input_blocked)) || m_source != RecordingSource::Viewport || !native_size())
        return;

    // Keep navigation and the editor overlays in the same projection as the native frame
    const auto target = output_extent();
    if (!target.width || !target.height || available.size.x <= 0.0f || available.size.y <= 0.0f)
        return;
    const float ratio = static_cast<float>(target.width) / static_cast<float>(target.height);
    const float width = std::min(available.size.x, available.size.y * ratio);
    const float height = width / ratio;
    available.position.x += (available.size.x - width) * 0.5f;
    available.position.y += (available.size.y - height) * 0.5f;
    available.size = {width, height};
}

void RecordingPanel::draw_resolution()
{
    const bool viewport = m_source == RecordingSource::Viewport;
    const bool editor = m_source == RecordingSource::Editor;
    const char* native = editor ? "Window (native)" : "Swapchain (native)";
    const auto& swapchain = m_engine.graphics().swapchain();
    const VideoExtent window{swapchain.width(), swapchain.height()};
    VideoExtent source{};
    try
    {
        source = render_extent();
    }
    catch (const std::exception& error)
    {
        ImGui::TextWrapped("%s", error.what());
        return;
    }

    auto& choice = size_choice();
    const auto view = viewport_extent(m_viewport);
    const auto label = [](const char* name, VideoExtent size)
    {
        return std::string(name) + "   " + std::to_string(size.width) + " x " + std::to_string(size.height);
    };
    const char* selected = use_viewport() ? "Viewport" : native;
    for (const auto& option : presets)
        if (option.size == choice.preset)
            selected = option.name;
    const float icon = ImGui::GetFontSize();
    const auto indicator = [&](ImVec2 pos, VideoExtent size, bool is_native, bool is_view)
    {
        const auto display = viewport && !is_native ? view : editor ? source : VideoExtent{};
        const auto content = capture_content_extent(size, display, !m_image_mode);
        const char* reason = is_view    ? "The viewport rectangle differs from the scene render size."
                             : editor   ? "The preset fits the full editor window into a different output size."
                             : viewport ? "The preset fits the displayed viewport into the output frame."
                                        : "The timeline is rendered at the swapchain size and resized to this preset.";
        scale_indicator(pos, icon, source, content, size, reason);
    };

    capture_property("Resolution");
    const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
    const float minimum = ImGui::CalcTextSize("Swapchain (native)   0000 x 0000").x + icon + 4.0f * gap;
    ImGui::SetNextWindowSizeConstraints({minimum, 0.0f}, {FLT_MAX, ImGui::GetTextLineHeightWithSpacing() * 11.0f});
    const bool open = ImGui::BeginCombo("##Resolution", selected);
    if (open)
    {
        const auto row = [&](const char* name, VideoExtent size, bool is_native, bool is_view)
        {
            const bool active = is_native ? native_size() : is_view ? use_viewport() : size_choice().preset == size;
            const auto corner = ImGui::GetCursorScreenPos();
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + icon + gap);
            const bool valid = size.width && size.height && (!is_native || source == window);
            const auto flags = valid ? ImGuiSelectableFlags_None : ImGuiSelectableFlags_Disabled;
            if (ImGui::Selectable(label(name, size).c_str(), active, flags))
            {
                choice = {is_view, is_native || is_view ? VideoExtent{} : size};
                (m_image_mode ? m_image_status : m_export_status).clear();
            }
            if (active)
                ImGui::SetItemDefaultFocus();
            if (valid)
                indicator(corner, size, is_native, is_view);
        };
        if (viewport)
            row("Viewport", view, false, true);
        row(native, window, true, false);
        ImGui::Separator();
        for (const auto& option : presets)
            row(option.name, option.size, false, false);
        ImGui::EndCombo();
    }
    capture_property("Size");
    const auto target = output_extent();
    ImGui::AlignTextToFramePadding();
    ImGui::Text("%u \xC3\x97 %u px", target.width, target.height);
    if (native_size() && source != window)
        ImGui::TextWrapped("This pipeline does not render at the swapchain resolution. Choose a preset.");
    else
    {
        ImGui::SameLine();
        auto pos = ImGui::GetCursorScreenPos();
        pos.y += (ImGui::GetFrameHeight() - icon) * 0.5f;
        ImGui::Dummy({icon, ImGui::GetFrameHeight()});
        indicator(pos, target, native_size(), use_viewport());
    }
}

void RecordingPanel::draw_export_settings()
{
    const bool timeline = m_source == RecordingSource::Scene;
    ImGui::PushID(m_image_mode ? "ImageOutput" : "VideoOutput");
    if (ImGui::BeginTable("##Settings", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX))
    {
        ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        draw_output_fields();
        draw_resolution();
        if (!m_image_mode)
        {
            capture_property("Frame rate");
            ImGui::InputScalar("##OutputFps", ImGuiDataType_S32, &m_export_fps, nullptr, nullptr, "%d fps");

            if (m_source == RecordingSource::Editor)
            {
                capture_property("Cursor");
                if (toolbar_button("##CaptureCursor", draw_cursor,
                                   m_include_cursor ? "Exclude cursor from recording" : "Include cursor in recording",
                                   m_include_cursor ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled))
                    m_include_cursor = !m_include_cursor;
            }
            else if (timeline)
            {
                capture_property("In point", "Start time on the camera timeline");
                ImGui::InputFloat("##ExportIn", &m_export_range[0], 0.0f, 0.0f, "%.3f s");
                capture_property("Out point", "End time on the camera timeline");
                ImGui::InputFloat("##ExportOut", &m_export_range[1], 0.0f, 0.0f, "%.3f s");
            }
        }
        ImGui::EndTable();
    }

    const bool available = m_ffmpeg.supports(selected_format().encoder);
    if (!available)
        ImGui::TextWrapped("This FFmpeg build lacks %s. Install or locate a compatible build.",
                           selected_format().encoder);
    const bool ready = !timeline || (recording_camera() && !m_track.keys.empty());
    if (!ready)
        ImGui::TextDisabled("Select a camera and add a key in Video mode");
    const char* action = m_image_mode ? "Capture image" : timeline ? "Export video" : "Start recording";
    const auto icon = m_image_mode ? icons::draw_camera : timeline ? icons::draw_save : draw_record;
    ImGui::Spacing();
    ImGui::BeginDisabled(!ready || !available || m_input_blocked);
    if (capture_button("##CaptureAction", action, icon, -1.0f))
    {
        if (m_image_mode)
            start_image();
        else
            start_export();
    }
    ImGui::EndDisabled();
    if (!m_image_mode && !timeline)
        ImGui::TextDisabled("3 s countdown   |   F9 to stop");
    ImGui::PopID();
}

std::filesystem::path RecordingPanel::export_destination() const
{
    const auto& buffer = m_image_mode ? m_image_path : m_export_path;
    auto destination = omega::path_from_utf8(buffer[0] ? std::string(buffer.data()) : default_filename());
    if (!destination.has_filename() || destination.filename() == "." || destination.filename() == "..")
        throw std::invalid_argument("Choose an output filename");
    if (!destination.is_absolute())
        destination = m_engine.projects().active_project()->root_directory() / destination;
    destination = std::filesystem::absolute(destination).lexically_normal();
    if (destination.extension().empty())
        destination += selected_format().extension;
    return destination;
}

void RecordingPanel::choose_export_directory()
{
    try
    {
        const auto destination = export_destination();
        const auto& project = *m_engine.projects().active_project();
        const oplatform::FileDialogDesc dialog{
            .mode = oplatform::FileDialogMode::SelectDirectory,
            .title = "Choose capture output folder",
            .initial_directory = std::filesystem::is_directory(destination.parent_path()) ? destination.parent_path()
                                                                                          : project.root_directory(),
            .filters = {}};

        if (const auto directory = oplatform::show_file_dialog(m_engine.platform().window(), dialog))
        {
            set_output_path(*directory / destination.filename());
            (m_image_mode ? m_image_status : m_export_status).clear();
        }
    }
    catch (const std::exception& error)
    {
        (m_image_mode ? m_image_status : m_export_status) = error.what();
    }
}

void RecordingPanel::start_image()
{
    try
    {
        const auto path = export_destination();
        if (capture_format(path) != &selected_format())
            throw std::invalid_argument(std::string("Choose a filename ending in ") + selected_format().extension);
        if (!std::filesystem::is_directory(path.parent_path()))
            throw std::invalid_argument("The output directory does not exist");

        // Repeated clicks create a sequence and never replace an earlier shot
        auto destination = path;
        for (unsigned i = 1; std::filesystem::exists(destination); ++i)
        {
            if (i > 99999)
                throw std::runtime_error("Choose a different image name");
            auto filename = path.stem();
            filename += "-" + std::to_string(i);
            filename += path.extension();
            destination = path.parent_path() / filename;
        }
        m_image.emplace(ImageJob{.destination = std::move(destination)});
        m_image_status.clear();
    }
    catch (const std::exception& error)
    {
        m_image_status = error.what();
    }
}

void RecordingPanel::finish_image(EditorPipeline& pipeline)
{
    auto job = std::move(*m_image);
    m_image.reset();
    try
    {
        m_engine.graphics().wait_rendered_frame();
        const auto frame = pipeline.recording_frame();
        // The next render can release the GPU buffer while FFmpeg encodes the owned copy
        std::vector<unsigned char> pixels(frame.begin(), frame.end());
        m_image_save = std::async(
            std::launch::async,
            [job = std::move(job), executable = m_ffmpeg.executable(), pixels = std::move(pixels)]()
            {
                VideoEncoder encoder(executable, job.destination, job.source, job.target, 1, job.pixels, job.display);
                encoder.write_frame(pixels);
                encoder.finish();
                return job.destination;
            });
    }
    catch (const std::exception& error)
    {
        m_image_status = error.what();
    }
    pipeline.release_recording_buffer();
}

void RecordingPanel::start_export()
{
    try
    {
        const bool live = m_source != RecordingSource::Scene;
        const double start = m_export_range[0];
        const double end = m_export_range[1];
        if (!live &&
            (!std::isfinite(start) || !std::isfinite(end) || start < 0.0 || end <= start || end > m_track.duration))
            throw std::invalid_argument("Choose a nonempty export range within the recording duration");
        if (m_export_fps < 1 || m_export_fps > 240)
            throw std::invalid_argument("Frame rate must be between 1 and 240");
        const auto target = output_extent();
        if (!target.width || !target.height)
            throw std::invalid_argument("No active capture area");
        if (native_size() && target != render_extent())
            throw std::runtime_error("This pipeline does not render at swapchain resolution");

        auto destination = export_destination();
        if (capture_format(destination) != &selected_format())
            throw std::invalid_argument(std::string("Choose a filename ending in ") + selected_format().extension);
        if (std::filesystem::exists(destination))
            throw std::invalid_argument("The output already exists. Choose a new filename");
        if (!std::filesystem::is_directory(destination.parent_path()))
            throw std::invalid_argument("The output directory does not exist");

        if (live)
        {
            m_live.emplace(LiveJob{.destination = std::move(destination),
                                   .output_extent = target,
                                   .fps = m_export_fps,
                                   .start = Clock::now() + std::chrono::seconds(3),
                                   .source_extent = std::nullopt,
                                   .source_format = std::nullopt,
                                   .last_slot = std::nullopt,
                                   .include_cursor = m_source == RecordingSource::Editor && m_include_cursor,
                                   .encoder = {}});
            m_export_status.clear();
            return;
        }

        const auto span_frames = (end - start) * m_export_fps;
        const auto tolerance = std::numeric_limits<float>::epsilon() * end * m_export_fps;
        const auto count = std::max(1u, static_cast<unsigned>(std::ceil(std::max(0.0, span_frames - tolerance))));
        m_export.emplace(ExportJob{.destination = std::move(destination),
                                   .output_extent = target,
                                   .fps = m_export_fps,
                                   .start = start,
                                   .frame_count = count,
                                   .source_extent = std::nullopt,
                                   .encoder = {}});
        m_export_pipeline = nullptr;
        m_export_status.clear();
        stop_preview();
    }
    catch (const std::exception& error)
    {
        m_export_status = error.what();
    }
}

bool RecordingPanel::prepare_export_frame(EditorPipeline& pipeline)
{
    if (m_image)
    {
        try
        {
            if (m_input_blocked || (m_source == RecordingSource::Scene && !m_export_pose_ready) ||
                (m_scene_mode && m_source == RecordingSource::Viewport && native_size() && !m_export_pose_ready))
                throw std::runtime_error("The capture camera is unavailable");

            auto& graphics = m_engine.graphics();
            m_image->source = pipeline.recording_extent(graphics, m_source);
            m_image->pixels = pipeline.recording_format(graphics, m_source);
            m_image->display = display_extent(m_image->source);
            m_image->target = output_extent();
            if (native_size() && m_image->target != m_image->source)
                throw std::runtime_error("The native capture size changed");
            if (m_source == RecordingSource::Viewport && (!m_image->display.width || !m_image->display.height))
                throw std::runtime_error("No active viewport to capture");
            pipeline.request_recording_frame(graphics, m_source);
            return true;
        }
        catch (const std::exception& error)
        {
            m_image_status = error.what();
            m_image.reset();
            pipeline.release_recording_buffer();
            return false;
        }
    }

    if (m_live && m_live->state == LiveState::Recording)
        return prepare_live_frame(pipeline);

    if (!m_export)
    {
        pipeline.release_recording_buffer();
        return false;
    }

    try
    {
        if (!m_export_pose_ready)
            throw std::runtime_error("The recording camera could not be prepared for export");
        if (m_export_pipeline && m_export_pipeline != &pipeline)
            throw std::runtime_error("Export canceled because the scene pipeline changed");

        auto& job = *m_export;
        const auto source = pipeline.recording_extent(m_engine.graphics(), RecordingSource::Scene);
        if ((native_size() && source != job.output_extent) || (job.source_extent && *job.source_extent != source))
            throw std::runtime_error("Export canceled because the render extent changed");

        if (!job.encoder)
        {
            const auto format = pipeline.recording_format(m_engine.graphics(), RecordingSource::Scene);
            job.encoder = std::make_unique<VideoEncoder>(m_ffmpeg.executable(), job.destination, source,
                                                         job.output_extent, job.fps, format);
            job.source_extent = source;
            m_export_pipeline = &pipeline;
        }

        pipeline.request_recording_frame(m_engine.graphics(), RecordingSource::Scene);
        return true;
    }
    catch (const std::exception& error)
    {
        m_export_status = error.what();
        m_export.reset();
        return false;
    }
}

float RecordingPanel::export_frame_delta(float editor_delta) const
{
    if (!m_export)
        return editor_delta;
    return m_export->frame == 0 ? 0.0f : 1.0f / static_cast<float>(m_export->fps);
}

void RecordingPanel::finish_export_frame(EditorPipeline& pipeline)
{
    if (m_image)
    {
        finish_image(pipeline);
        return;
    }

    try
    {
        // The staging buffer is reused only after the submitted copy completes
        m_engine.graphics().wait_rendered_frame();
        if (m_live)
        {
            m_live->encoder->submit(m_live->capture_slot, pipeline.recording_frame());
            m_live->last_slot = m_live->capture_slot;
            return;
        }
        auto& job = *m_export;
        job.encoder->write_frame(pipeline.recording_frame());
        if (++job.frame == job.frame_count)
        {
            job.encoder->finish();
            m_export_status = "Saved " + omega::path_to_utf8(job.destination);
            m_export.reset();
        }
    }
    catch (const std::exception& error)
    {
        m_export_status = error.what();
        m_export.reset();
        m_live.reset();
    }
}

void RecordingPanel::draw_live_status()
{
    const auto& job = *m_live;
    const auto elapsed = std::chrono::duration<double>(Clock::now() - job.start).count();
    if (job.state == LiveState::Recording)
    {
        ImGui::BeginDisabled(!job.last_slot);
        const bool stop = toolbar_button("##StopLive", draw_stop, "Stop and save recording (F9)");
        ImGui::EndDisabled();
        if (stop)
        {
            stop_live_recording();
            return;
        }
        ImGui::SameLine();
        if (toolbar_button("##CancelLive", icons::draw_close, "Cancel recording and discard the video"))
        {
            cancel_live_recording();
            return;
        }
        ImGui::SameLine();
    }

    ImGui::AlignTextToFramePadding();
    if (job.state == LiveState::Canceling)
        ImGui::TextUnformatted("Discarding recording");
    else if (job.state == LiveState::Saving)
        ImGui::TextUnformatted("Saving recording");
    else if (elapsed < 0.0)
        ImGui::Text("Recording in %.0f s", std::ceil(-elapsed));
    else
    {
        ImGui::Text("Recording  %.1f s", elapsed);
        ImGui::SameLine();
        ImGui::TextDisabled("F9 to stop");
    }
    ImGui::TextWrapped("%s", omega::path_to_utf8(job.destination.filename()).c_str());
    draw_video_size(job.output_extent, job.fps, job.source_extent, job.display);
}

void RecordingPanel::update_live_recording()
{
    if (!m_live)
        return;

    if (m_live->encoder)
    {
        if (const auto result = m_live->encoder->result())
        {
            if (m_live->state == LiveState::Canceling)
                m_export_status = "Recording canceled";
            else
                m_export_status = result->empty() ? "Saved " + omega::path_to_utf8(m_live->destination) : *result;
            m_live.reset();
            return;
        }
    }

    if (m_live->state == LiveState::Recording &&
        (ImGui::IsKeyPressed(ImGuiKey_F9, false) || Clock::now() - m_live->start >= std::chrono::hours(1)))
        stop_live_recording();
}

bool RecordingPanel::capture_cursor() const
{
    return m_live && m_live->state == LiveState::Recording && m_live->include_cursor && Clock::now() >= m_live->start;
}

void RecordingPanel::stop_live_recording()
{
    auto& job = *m_live;
    if (!job.last_slot)
    {
        m_live.reset();
        m_export_status = "Recording canceled before the first frame";
        return;
    }

    const double seconds = std::clamp(std::chrono::duration<double>(Clock::now() - job.start).count(), 0.0, 3600.0);
    const auto frames = static_cast<unsigned>(std::ceil(seconds * job.fps));
    job.encoder->finish(std::max(frames, *job.last_slot + 1U));
    job.state = LiveState::Saving;
}

void RecordingPanel::cancel_live_recording()
{
    auto& job = *m_live;
    if (!job.encoder)
    {
        m_live.reset();
        m_export_status = "Recording canceled";
        return;
    }

    job.state = LiveState::Canceling;
    job.encoder->cancel();
}

bool RecordingPanel::prepare_live_frame(EditorPipeline& pipeline)
{
    auto& job = *m_live;
    const double elapsed = std::chrono::duration<double>(Clock::now() - job.start).count();
    if (elapsed < 0.0)
        return false;
    const auto slot = static_cast<unsigned>(elapsed * job.fps);
    if (job.last_slot && slot <= *job.last_slot)
        return false;

    try
    {
        auto& graphics = m_engine.graphics();
        if (m_scene_mode && m_source == RecordingSource::Viewport && native_size() && !m_export_pose_ready)
            throw std::runtime_error("The viewport camera is unavailable");
        const auto extent = pipeline.recording_extent(graphics, m_source);
        const auto display = display_extent(extent);
        if (!display.width || !display.height)
        {
            stop_live_recording();
            return false;
        }
        if (!job.encoder)
        {
            // The window or viewport can change during the countdown
            job.output_extent = output_extent();
            if (native_size() && extent != job.output_extent)
                throw std::runtime_error("The native capture size changed");
        }
        const auto format = pipeline.recording_format(graphics, m_source);
        if (job.encoder && (job.source_extent != extent || job.source_format != format || job.display != display))
        {
            stop_live_recording();
            return false;
        }

        pipeline.request_recording_frame(graphics, m_source);
        if (!job.encoder)
        {
            job.encoder = std::make_unique<LiveVideo>(m_ffmpeg.executable(), job.destination, extent, job.output_extent,
                                                      job.fps, format, display);
            job.display = display;
            job.source_extent = extent;
            job.source_format = format;
        }
        job.capture_slot = slot;
        return true;
    }
    catch (const std::exception& error)
    {
        pipeline.release_recording_buffer();
        m_export_status = error.what();
        m_live.reset();
        return false;
    }
}

void RecordingPanel::cancel_key_drag()
{
    if (m_drag_start)
    {
        m_playhead = *m_drag_start;
        m_drag_start.reset();
    }
}

void RecordingPanel::stop_preview()
{
    m_preview = false;
    m_playing = false;
}

std::optional<CameraSelection> RecordingPanel::update_preview()
{
    m_export_pose_ready = false;
    m_follows_viewport = false;
    if (!m_drawn || m_input_blocked)
    {
        cancel_key_drag();
        m_pose_draft.reset();
    }

    if (m_export && (!m_drawn || m_input_blocked || m_source != RecordingSource::Scene))
    {
        m_export.reset();
        m_export_status = "Export canceled because the Capture panel is inactive";
    }

    if (m_source != RecordingSource::Scene)
    {
        const bool recording = m_live && m_live->state == LiveState::Recording;
        if (m_scene_mode && (recording || (m_drawn && !m_input_blocked)))
        {
            if (m_camera_override && !valid_camera(*m_camera_override))
                m_camera_override.reset();
            if (m_source == RecordingSource::Viewport && native_size())
            {
                const auto camera = m_camera_override.value_or(m_viewport.camera());
                if (!valid_camera(camera))
                    return std::nullopt;
                if (camera == m_viewport.camera() && camera.entity == m_editor_camera && m_viewport.auto_aspect_ratio())
                {
                    m_export_pose_ready = true;
                    return std::nullopt;
                }
                // Navigation can move the editor camera after the first preview evaluation
                if (camera.entity == m_editor_camera)
                    m_engine.transforms().invalidate_cache(camera.entity);
                const auto world = m_engine.transforms().get_world_matrix(camera.entity);
                omega::Vector3 scale;
                omega::Vector3 skew;
                omega::Vector4 perspective;
                CameraPose pose;
                if (!omega::decompose(world, scale, pose.rotation, pose.position, skew, perspective))
                    return std::nullopt;
                pose.rotation = omega::normalize(pose.rotation);
                m_follows_viewport = camera == m_viewport.camera() && camera.entity == m_editor_camera;
                return preview_camera(camera, pose, output_extent());
            }
            return m_camera_override;
        }
        return std::nullopt;
    }

    if (!m_export && (!m_drawn || m_input_blocked || (!m_preview && !m_image_mode)))
    {
        stop_preview();
        return std::nullopt;
    }

    const auto camera = recording_camera();
    if (!camera || m_track.keys.empty())
    {
        if (m_export)
        {
            m_export.reset();
            m_export_status = "Export canceled because the recording camera or keys are missing";
        }
        stop_preview();
        return std::nullopt;
    }

    const auto pose =
        m_export ? m_track.evaluate(
                       static_cast<float>(m_export->start + static_cast<double>(m_export->frame) / m_export->fps))
        : m_pose_draft && m_selected_key == m_playhead ? m_pose_draft
                                                       : m_track.evaluate(m_drag_start.value_or(m_playhead));
    if (!pose)
        return std::nullopt;
    return preview_camera(*camera, *pose, m_export ? m_export->output_extent : output_extent());
}

std::optional<CameraSelection> RecordingPanel::preview_camera(CameraSelection camera, CameraPose pose,
                                                              VideoExtent target)
{
    if (!target.width || !target.height)
        return std::nullopt;
    const float export_aspect = static_cast<float>(target.width) / static_cast<float>(target.height);
    auto& components = m_engine.components();
    auto* transform = components.get<omega::Transform>(m_preview_entity);
    if (!transform)
        return std::nullopt;

    const bool moved = transform->position != pose.position || transform->rotation != pose.rotation;
    bool changed = moved || m_preview_source != camera;
    if (camera.type == omega::CameraType::Perspective)
    {
        auto* projection = components.get<omega::PerspectiveCamera>(m_preview_entity);
        if (!projection)
            return std::nullopt;
        const auto before = projection->proj;
        *projection = *components.get<omega::PerspectiveCamera>(camera.entity);
        projection->proj.aspect_ratio = export_aspect;
        const auto& p = projection->proj;
        changed |= before.field_of_view != p.field_of_view || before.aspect_ratio != p.aspect_ratio ||
                   before.near_plane != p.near_plane || before.far_plane != p.far_plane;
    }
    else
    {
        auto* projection = components.get<omega::OrthogonalCamera>(m_preview_entity);
        if (!projection)
            return std::nullopt;
        const auto before = projection->proj;
        *projection = *components.get<omega::OrthogonalCamera>(camera.entity);
        auto& p = projection->proj;
        const float center = (p.left + p.right) * 0.5f;
        const float half_width = (p.top - p.bottom) * export_aspect * 0.5f;
        p.left = center - half_width;
        p.right = center + half_width;
        changed |= before.left != p.left || before.right != p.right || before.bottom != p.bottom ||
                   before.top != p.top || before.near_plane != p.near_plane || before.far_plane != p.far_plane;
    }

    // The timeline runs after the ECS update, so render features need the events in this frame
    auto& events = m_engine.events();
    if (moved)
    {
        transform->position = pose.position;
        transform->rotation = pose.rotation;
        m_engine.transforms().invalidate_cache(m_preview_entity);
        m_engine.cameras().invalidate(m_preview_entity, omega::CameraType::Perspective);
        m_engine.cameras().invalidate(m_preview_entity, omega::CameraType::Orthographic);
        events.publish_current(
            omega::ComponentEvent<omega::Transform>{omega::ComponentEventType::Modified, m_preview_entity});
        events.publish_current(omega::WorldTransformChangedEvent{m_preview_entity});
    }
    else if (changed)
        m_engine.cameras().invalidate(m_preview_entity, camera.type);

    // Event consumers read the final pose even when navigation evaluates the preview twice
    if (changed && !m_preview_changed)
    {
        if (camera.type == omega::CameraType::Perspective)
            events.publish_current(
                omega::ComponentEvent<omega::PerspectiveCamera>{omega::ComponentEventType::Modified, m_preview_entity});
        else
            events.publish_current(
                omega::ComponentEvent<omega::OrthogonalCamera>{omega::ComponentEventType::Modified, m_preview_entity});
        m_preview_changed = true;
    }
    m_preview_source = camera;
    m_export_pose_ready = true;
    return CameraSelection{m_preview_entity, camera.type};
}

} // namespace omega_editor
