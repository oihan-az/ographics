#include <omega_editor/recording/camera_track.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

namespace
{

constexpr uint32_t format_version = 1;
constexpr std::size_t max_file_size = 8 * 1024 * 1024;
constexpr std::size_t max_keys = 10000;

const char* camera_type_name(omega::CameraType type)
{
    return type == omega::CameraType::Perspective ? "perspective" : "orthographic";
}

} // namespace

std::optional<CameraPose> CameraTrack::evaluate(float time) const
{
    if (keys.empty() || !std::isfinite(time))
        return std::nullopt;

    const auto next = std::ranges::upper_bound(keys, time, {}, &CameraKey::time);
    if (next == keys.begin())
        return next->pose;
    if (next == keys.end())
        return keys.back().pose;

    const auto& start = *(next - 1);
    const auto& end = *next;
    const float fraction = (time - start.time) / (end.time - start.time);
    return CameraPose{glm::mix(start.pose.position, end.pose.position, fraction),
                      glm::normalize(glm::slerp(start.pose.rotation, end.pose.rotation, fraction))};
}

void CameraTrack::validate() const
{
    if (!std::isfinite(duration) || duration <= 0.0f || duration > max_duration)
        throw std::invalid_argument("Duration must be greater than zero and at most one hour");
    if (keys.size() > max_keys)
        throw std::invalid_argument("Camera track has too many keys");

    float previous = -1.0f;
    for (const CameraKey& key : keys)
    {
        if (!std::isfinite(key.time) || key.time < 0.0f || key.time > duration)
            throw std::invalid_argument("Key time must be inside the recording duration");
        if (key.time <= previous)
            throw std::invalid_argument("Each camera key must have a unique time");
        previous = key.time;

        const auto& p = key.pose.position;
        const float rotation_length = glm::dot(key.pose.rotation, key.pose.rotation);
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) || !std::isfinite(rotation_length) ||
            std::abs(rotation_length - 1.0f) > 0.001f)
            throw std::invalid_argument("Camera keys require a finite position and unit rotation");
    }
}

CameraTrack CameraTrack::load(const std::filesystem::path& path)
{
    const auto document = omega::parse_json_document(omega::read_text_file(path, max_file_size), 16);
    if (omega::json_uint32(document.at("format_version")) != format_version)
        throw std::runtime_error("Unsupported camera track format version");

    CameraTrack track;
    track.camera_id = document.at("camera_id").get<std::string>();
    track.use_editor_camera = document.value("use_editor_camera", false);
    const auto type = document.at("camera_type").get<std::string>();
    if (type == "orthographic")
        track.camera_type = omega::CameraType::Orthographic;
    else if (type != "perspective")
        throw std::runtime_error("Unknown recording camera type");

    track.duration = omega::json_float(document.at("duration"));
    const auto& keys_json = document.at("keys");
    if (!keys_json.is_array() || keys_json.size() > max_keys)
        throw std::runtime_error("Invalid camera key list");

    track.keys.reserve(keys_json.size());
    for (const auto& entry : keys_json)
    {
        const auto& p = entry.at("position");
        const auto& r = entry.at("rotation");
        if (!p.is_array() || p.size() != 3 || !r.is_array() || r.size() != 4)
            throw std::runtime_error("Invalid camera key pose");

        track.keys.push_back(
            {omega::json_float(entry.at("time")),
             {{omega::json_float(p[0]), omega::json_float(p[1]), omega::json_float(p[2])},
              {omega::json_float(r[0]), omega::json_float(r[1]), omega::json_float(r[2]), omega::json_float(r[3])}}});
    }

    track.validate();
    for (auto& key : track.keys)
        key.pose.rotation = glm::normalize(key.pose.rotation);
    return track;
}

void CameraTrack::save(const std::filesystem::path& path) const
{
    validate();

    nlohmann::json keys_json = nlohmann::json::array();
    for (const auto& key : keys)
    {
        const auto& p = key.pose.position;
        const auto& r = key.pose.rotation;
        keys_json.push_back({{"time", key.time}, {"position", {p.x, p.y, p.z}}, {"rotation", {r.w, r.x, r.y, r.z}}});
    }

    const nlohmann::json document = {{"format_version", format_version},
                                     {"camera_id", camera_id},
                                     {"use_editor_camera", use_editor_camera},
                                     {"camera_type", camera_type_name(camera_type)},
                                     {"duration", duration},
                                     {"keys", std::move(keys_json)}};
    const std::string contents = document.dump(4) + '\n';
    if (contents.size() > max_file_size)
        throw std::runtime_error("Camera track exceeds the supported file size");

    std::filesystem::create_directories(path.parent_path());
    omega::AtomicFileWriter writer(path);
    writer.stream() << contents;
    writer.commit();
}

} // namespace omega_editor
