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

#include <omega/engine/engine.hpp>
#include <omega_project/project.hpp>
#include <omega_scene/name/entity_name.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <utility>
#include <stdexcept>
#include <limits>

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

std::string camera_label(CameraSelection camera, const omega::ComponentSystem& components)
{
    const char* type = camera.type == omega::CameraType::Perspective ? "Perspective" : "Orthographic";
    return omega::entity_display_name(camera.entity, components) + " (" + type + ")";
}

} // namespace

RecordingPanel::RecordingPanel(omega::Engine& engine, SceneDocument& document, const CameraViewport& viewport,
                               const omega::Entity& editor_camera)
    : m_engine(engine), m_document(document), m_viewport(viewport), m_editor_camera(editor_camera)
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
    return "Recording";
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

void RecordingPanel::begin_frame(bool scene_mode, bool input_blocked)
{
    m_drawn = false;
    m_scene_mode = scene_mode;
    m_input_blocked = input_blocked;

    if (!scene_mode)
        return;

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

    if (!m_engine.entities().is_alive(entity))
        return std::nullopt;

    const auto& components = m_engine.components();
    const bool has_camera = m_track.camera_type == omega::CameraType::Perspective
                                ? components.has<omega::PerspectiveCamera>(entity)
                                : components.has<omega::OrthogonalCamera>(entity);
    if (!has_camera)
        return std::nullopt;

    return CameraSelection{entity, m_track.camera_type};
}

void RecordingPanel::draw_camera_picker(std::optional<CameraSelection> camera)
{
    const auto& components = m_engine.components();
    const std::string label = camera ? camera_label(*camera, components)
                                     : (m_track.camera_id.empty() ? "Select a recording camera" : "Camera missing");
    const float height = ImGui::GetFrameHeight();
    constexpr float icon_size = 16.0f;
    const auto origin = ImGui::GetCursorScreenPos();
    icons::draw_camera(ImGui::GetWindowDrawList(), {origin.x, origin.y + (height - icon_size) * 0.5f}, icon_size,
                       ImGui::GetColorU32(ImGuiCol_TextDisabled));
    ImGui::Dummy({icon_size, height});
    ImGui::SameLine();
    ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x, 280.0f));
    if (!ImGui::BeginCombo("##RecordingCamera", label.c_str()))
        return;

    const auto draw_choice = [&](CameraSelection candidate)
    {
        const auto entity = candidate.entity;
        const bool selected = camera == candidate;
        ImGui::PushID(static_cast<int>(entity.index));
        ImGui::PushID(static_cast<int>(candidate.type));
        const auto name = camera_label(candidate, components);
        if (ImGui::Selectable(name.c_str(), selected) && !selected)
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
    ImGui::PushID("CameraRecording");
    if (!m_scene_mode || m_track_path.empty())
    {
        ImGui::TextDisabled("%s", m_scene_mode ? "Save the scene to create its camera timeline"
                                               : "Camera recording is available in Scene mode");
        draw_export();
        ImGui::PopID();
        return;
    }

    if (m_load_failed)
    {
        ImGui::TextWrapped("Could not load camera track. %s", m_error.c_str());
        if (toolbar_button("##Reload", icons::draw_reset, "Reload camera track"))
            load_track();
        draw_export();
        ImGui::PopID();
        return;
    }

    m_drawn = true;
    if (m_export)
    {
        draw_export();
        ImGui::PopID();
        return;
    }
    draw_camera_picker(recording_camera());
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
    draw_export();
    if (!m_error.empty())
        ImGui::TextWrapped("%s", m_error.c_str());

    ImGui::PopID();
}

void RecordingPanel::draw_export()
{
    ImGui::SeparatorText("Video Export");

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
        ImGui::TextUnformatted("Exporting MP4");

        const auto filename = omega::path_to_utf8(job.destination.filename());
        ImGui::TextWrapped("%s", filename.c_str());
        ImGui::TextDisabled("%u \xC3\x97 %u  |  %d fps", job.output_extent.width, job.output_extent.height, job.fps);

        char progress[64];
        std::snprintf(progress, sizeof(progress), "%u / %u frames", job.frame, job.frame_count);
        ImGui::ProgressBar(static_cast<float>(job.frame) / static_cast<float>(job.frame_count),
                           {-1.0f, ImGui::GetFrameHeight()}, progress);
        return;
    }

    if (draw_ffmpeg_controls())
    {
        ImGui::Spacing();
        const bool has_timeline = m_scene_mode && !m_track_path.empty() && !m_load_failed;
        draw_export_settings(draw_capture_picker(has_timeline));
    }

    if (!m_export_status.empty())
    {
        ImGui::Spacing();
        ImGui::TextWrapped("%s", m_export_status.c_str());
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
    if (!ready)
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

bool RecordingPanel::draw_capture_picker(bool has_timeline)
{
    const bool editor = m_capture_editor || !has_timeline;
    draw_capture_icon(draw_capture);
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Capture");
    ImGui::SameLine();

    ImGui::BeginDisabled(!has_timeline);
    draw_capture_icon(editor ? draw_editor_window : icons::draw_camera);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x, 240.0f));
    if (ImGui::BeginCombo("##Capture", editor ? "Editor walkthrough" : "Camera timeline"))
    {
        if (widgets::icon_menu_item("Camera timeline", icons::draw_camera))
            m_capture_editor = false;
        if (widgets::icon_menu_item("Editor walkthrough", draw_editor_window))
            m_capture_editor = true;
        ImGui::EndCombo();
    }
    ImGui::EndDisabled();
    return m_capture_editor || !has_timeline;
}

void RecordingPanel::draw_export_settings(bool live)
{
    if (ImGui::BeginTable("##ExportSettings", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX))
    {
        ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        const auto property = [](const char* label, const char* tooltip = nullptr)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(label);
            if (tooltip && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                ImGui::SetTooltip("%s", tooltip);
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-1.0f);
        };

        property("Output", "Relative paths are saved in the project folder");
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float browse_width = ImGui::GetFrameHeight() + spacing;
        ImGui::SetNextItemWidth(std::max(1.0f, ImGui::GetContentRegionAvail().x - browse_width));
        ImGui::InputTextWithHint("##OutputPath", live ? "editor-walkthrough.mp4" : "camera-track.mp4",
                                 m_export_path.data(), m_export_path.size());
        ImGui::SameLine();
        ImGui::BeginDisabled(!oplatform::file_dialogs_supported());
        if (toolbar_button("##OutputDirectory", icons::draw_open_folder, "Choose output folder"))
            choose_export_directory(live);
        ImGui::EndDisabled();

        property("Resolution", "Output dimensions. Frames are scaled from the scene render resolution");
        const float separator_width = ImGui::CalcTextSize("\xC3\x97").x + 2.0f * spacing;
        const float dimension_width = std::max(1.0f, (ImGui::GetContentRegionAvail().x - separator_width) * 0.5f);
        ImGui::SetNextItemWidth(dimension_width);
        ImGui::InputScalar("##OutputWidth", ImGuiDataType_S32, &m_export_size[0], nullptr, nullptr, "%d px");
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Output width in pixels");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("\xC3\x97");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputScalar("##OutputHeight", ImGuiDataType_S32, &m_export_size[1], nullptr, nullptr, "%d px");
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Output height in pixels");

        property("Frame rate");
        ImGui::InputScalar("##OutputFps", ImGuiDataType_S32, &m_export_fps, nullptr, nullptr, "%d fps");

        if (live)
        {
            property("Cursor");
            if (toolbar_button("##CaptureCursor", draw_cursor,
                               m_include_cursor ? "Exclude cursor from recording" : "Include cursor in recording",
                               m_include_cursor ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled))
                m_include_cursor = !m_include_cursor;
        }
        else
        {
            property("In point", "Start time on the camera timeline");
            ImGui::InputFloat("##ExportIn", &m_export_range[0], 0.0f, 0.0f, "%.3f s");
            property("Out point", "End time on the camera timeline");
            ImGui::InputFloat("##ExportOut", &m_export_range[1], 0.0f, 0.0f, "%.3f s");
        }
        ImGui::EndTable();
    }

    const bool can_export = live || (recording_camera().has_value() && !m_track.keys.empty());
    const char* tooltip = live         ? "Record editor walkthrough after a 3-second countdown (F9 to stop)"
                          : can_export ? "Export scene video to MP4"
                                       : "Choose a recording camera and add a key to export";
    ImGui::BeginDisabled(!can_export);
    if (toolbar_button("##ExportMp4", live ? draw_record : icons::draw_save, tooltip, ImGuiCol_CheckMark))
        start_export(live);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("MP4 \xC2\xB7 H.264");
}

std::filesystem::path RecordingPanel::export_destination(bool live) const
{
    const char* fallback = live ? "editor-walkthrough.mp4" : "camera-track.mp4";
    const char* name = m_export_path[0] ? m_export_path.data() : fallback;
    auto destination = omega::path_from_utf8(name);
    if (!destination.is_absolute())
        destination = m_engine.projects().active_project()->root_directory() / destination;
    destination = std::filesystem::absolute(destination).lexically_normal();
    if (destination.extension().empty())
        destination += ".mp4";
    return destination;
}

void RecordingPanel::choose_export_directory(bool live)
{
    try
    {
        const auto destination = export_destination(live);
        const auto& project = *m_engine.projects().active_project();
        const oplatform::FileDialogDesc dialog{
            .mode = oplatform::FileDialogMode::SelectDirectory,
            .title = "Choose MP4 output folder",
            .initial_directory = std::filesystem::is_directory(destination.parent_path()) ? destination.parent_path()
                                                                                          : project.root_directory(),
            .filters = {}};

        if (const auto directory = oplatform::show_file_dialog(m_engine.platform().window(), dialog))
        {
            auto filename = destination.filename();
            if (filename.empty())
                filename = live ? "editor-walkthrough.mp4" : "camera-track.mp4";
            const auto path = omega::path_to_utf8(*directory / filename);
            if (path.size() >= m_export_path.size())
                throw std::invalid_argument("The selected output path is too long");

            std::ranges::copy(path, m_export_path.begin());
            m_export_path[path.size()] = '\0';
            m_export_status.clear();
        }
    }
    catch (const std::exception& error)
    {
        m_export_status = error.what();
    }
}

void RecordingPanel::start_export(bool live)
{
    try
    {
        const double start = m_export_range[0];
        const double end = m_export_range[1];
        if (!live &&
            (!std::isfinite(start) || !std::isfinite(end) || start < 0.0 || end <= start || end > m_track.duration))
            throw std::invalid_argument("Choose a nonempty export range within the recording duration");
        if (m_export_fps < 1 || m_export_fps > 240)
            throw std::invalid_argument("Frame rate must be between 1 and 240");
        for (const int size : m_export_size)
            if (size < 2 || size > 8192 || size % 2 != 0)
                throw std::invalid_argument("Width and height must be even and between 2 and 8192");

        auto destination = export_destination(live);
        if (destination.extension() != ".mp4" && destination.extension() != ".MP4")
            throw std::invalid_argument("Choose an MP4 output filename");
        if (std::filesystem::exists(destination))
            throw std::invalid_argument("The output already exists. Choose a new filename");
        if (!std::filesystem::is_directory(destination.parent_path()))
            throw std::invalid_argument("The output directory does not exist");

        if (live)
        {
            m_live.emplace(LiveJob{
                .destination = std::move(destination),
                .output_extent = {static_cast<unsigned>(m_export_size[0]), static_cast<unsigned>(m_export_size[1])},
                .fps = m_export_fps,
                .start = Clock::now() + std::chrono::seconds(3),
                .source_extent = std::nullopt,
                .source_format = std::nullopt,
                .last_slot = std::nullopt,
                .include_cursor = m_include_cursor,
                .encoder = {}});
            m_export_status.clear();
            return;
        }

        const auto span_frames = (end - start) * m_export_fps;
        const auto tolerance = std::numeric_limits<float>::epsilon() * end * m_export_fps;
        const auto count = std::max(1u, static_cast<unsigned>(std::ceil(std::max(0.0, span_frames - tolerance))));
        m_export.emplace(ExportJob{
            .destination = std::move(destination),
            .output_extent = {static_cast<unsigned>(m_export_size[0]), static_cast<unsigned>(m_export_size[1])},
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
        if (job.source_extent && *job.source_extent != source)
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
        ImGui::TextUnformatted("Discarding walkthrough");
    else if (job.state == LiveState::Saving)
        ImGui::TextUnformatted("Saving walkthrough");
    else if (elapsed < 0.0)
        ImGui::Text("Recording in %.0f s", std::ceil(-elapsed));
    else
    {
        ImGui::Text("Recording  %.1f s", elapsed);
        ImGui::SameLine();
        ImGui::TextDisabled("F9 to stop");
    }
    ImGui::TextWrapped("%s", omega::path_to_utf8(job.destination.filename()).c_str());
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
        const auto extent = pipeline.recording_extent(graphics, RecordingSource::Editor);
        const auto format = pipeline.recording_format(graphics, RecordingSource::Editor);
        if (job.encoder && (job.source_extent != extent || job.source_format != format))
        {
            stop_live_recording();
            return false;
        }

        pipeline.request_recording_frame(graphics, RecordingSource::Editor);
        if (!job.encoder)
        {
            job.encoder = std::make_unique<LiveVideo>(m_ffmpeg.executable(), job.destination, extent, job.output_extent,
                                                      job.fps, format);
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
    if (!m_drawn || m_input_blocked)
    {
        cancel_key_drag();
        m_pose_draft.reset();
    }

    if (m_export && (!m_drawn || m_input_blocked))
    {
        m_export.reset();
        m_export_status = "Export canceled because the Recording panel is inactive";
    }

    if (!m_export && (!m_drawn || !m_preview))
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
    const auto export_aspect = m_export ? static_cast<float>(m_export->output_extent.width) /
                                              static_cast<float>(m_export->output_extent.height)
                                        : 0.0f;
    auto& components = m_engine.components();
    auto* transform = components.get<omega::Transform>(m_preview_entity);
    if (!pose || !transform)
        return std::nullopt;

    if (camera->type == omega::CameraType::Perspective)
    {
        auto* projection = components.get<omega::PerspectiveCamera>(m_preview_entity);
        if (!projection)
            return std::nullopt;
        *projection = *components.get<omega::PerspectiveCamera>(camera->entity);
        if (m_export)
            projection->proj.aspect_ratio = export_aspect;
    }
    else
    {
        auto* projection = components.get<omega::OrthogonalCamera>(m_preview_entity);
        if (!projection)
            return std::nullopt;
        *projection = *components.get<omega::OrthogonalCamera>(camera->entity);
        if (m_export)
        {
            auto& p = projection->proj;
            const float center = (p.left + p.right) * 0.5f;
            const float half_width = (p.top - p.bottom) * export_aspect * 0.5f;
            p.left = center - half_width;
            p.right = center + half_width;
        }
    }

    transform->position = pose->position;
    transform->rotation = pose->rotation;
    m_engine.transforms().invalidate_cache(m_preview_entity);
    m_engine.cameras().invalidate(m_preview_entity, camera->type);
    m_export_pose_ready = m_export.has_value();
    return CameraSelection{m_preview_entity, camera->type};
}

} // namespace omega_editor
