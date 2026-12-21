#include <omega_editor/panels/recording_panel.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_editor/widgets/icon_button.hpp>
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
    {
        ImGui::SeparatorText("Selected Key");
        ImGui::TextDisabled("Select a key on the timeline");
        return;
    }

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
        ImGui::PopID();
        return;
    }

    if (m_load_failed)
    {
        ImGui::TextWrapped("Could not load camera track. %s", m_error.c_str());
        if (toolbar_button("##Reload", icons::draw_reset, "Reload camera track"))
            load_track();
        ImGui::PopID();
        return;
    }

    m_drawn = true;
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
    if (!m_error.empty())
        ImGui::TextWrapped("%s", m_error.c_str());

    ImGui::PopID();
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
    if (!m_drawn || m_input_blocked)
    {
        cancel_key_drag();
        m_pose_draft.reset();
    }

    if (!m_drawn || !m_preview)
    {
        stop_preview();
        return std::nullopt;
    }

    const auto camera = recording_camera();
    if (!camera || m_track.keys.empty())
    {
        stop_preview();
        return std::nullopt;
    }

    const auto pose = m_pose_draft && m_selected_key == m_playhead
                          ? m_pose_draft
                          : m_track.evaluate(m_drag_start.value_or(m_playhead));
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
    }
    else
    {
        auto* projection = components.get<omega::OrthogonalCamera>(m_preview_entity);
        if (!projection)
            return std::nullopt;
        *projection = *components.get<omega::OrthogonalCamera>(camera->entity);
    }

    transform->position = pose->position;
    transform->rotation = pose->rotation;
    m_engine.transforms().invalidate_cache(m_preview_entity);
    m_engine.cameras().invalidate(m_preview_entity, camera->type);
    return CameraSelection{m_preview_entity, camera->type};
}

} // namespace omega_editor
