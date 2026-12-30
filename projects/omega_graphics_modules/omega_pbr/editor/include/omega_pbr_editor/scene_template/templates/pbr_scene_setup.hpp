#ifndef OMEGA_PBR_EDITOR_SCENE_SETUP_HPP
#define OMEGA_PBR_EDITOR_SCENE_SETUP_HPP

#include <omega_editor/scene_template/scene_template_registry.hpp>
#include <omega/core/math/vector3.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace omega_editor::pbr
{
struct CameraShot
{
    const char* name;
    omega::Vector3 eye;
    omega::Vector3 target;
    float vertical_fov;
};

struct FixtureLight
{
    const char* name;
    omega::Vector3 position;
    omega::Vector3 color;
    float intensity;
    float range;
    // A target turns a point source into a spotlight. Angles are full cone angles
    std::optional<omega::Vector3> target = std::nullopt;
    float inner = 40.0f;
    float outer = 78.0f;
    float shadow_near_plane = 0.05f;
};

struct PbrSceneSettings
{
    const char* key;
    const char* name;
    const char* description;
    const char* source;
    uint64_t cpu_mib;
    uint64_t gpu_mib;
    CameraShot opening;
    CameraShot detail;
    omega::Vector3 sun_direction;
    omega::Vector3 sun_color;
    float sun_intensity;
    omega::Vector3 cascade_splits;
    float shadow_distance;
    float caster_distance;
    float extinction;
    float anisotropy;
    float diffuse_ibl;
    float specular_ibl;
    float min_exposure;
    float max_exposure;
    float compensation_ev;
    uint32_t shadow_pages = 2;
};

void validate_package(const std::filesystem::path& directory, const char* source, const char* name);
std::filesystem::path model_path(const std::filesystem::path& directory, const char* source);
void copy_credits(SceneTemplateContext context, const char* source);
void add_view(SceneTemplateContext context, const CameraShot& shot, float far_plane);
void add_sun(SceneTemplateContext context, const PbrSceneSettings& settings);
void add_lamp(SceneTemplateContext context, const FixtureLight& lamp);
SceneTemplateDesc describe_scene(const PbrSceneSettings& settings, const omega::ProjectRuntimeConfig& defaults);

} // namespace omega_editor::pbr

#endif // OMEGA_PBR_EDITOR_SCENE_SETUP_HPP
