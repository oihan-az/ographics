#include <omega/engine/engine.hpp>

#include <omega/assets/model_importer.hpp>
#include <omega/model/model_system.hpp>
#include <omega/lighting/directional_light.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>

#include <omega/graphics/graphics_system.hpp>
#include <omega/graphics/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega/graphics/pipelines/scene_presentation_pipeline.hpp>

#include <omega/transform/transform.hpp>
#include <omega/camera/camera.hpp>
#include <omega/atmosphere/atmosphere.hpp>
#include <omega/shadows/directional_shadow.hpp>
#include <omega/shadows/point_shadow.hpp>
#include <omega/shadows/spot_shadow.hpp>
#include <omega/shadows/shadow_caster.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/material/materials/opaque_material.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>

#include <chrono>
#include <filesystem>
#include <memory>
#include <stdexcept>

int main(int argc, char** argv)
{
    omega::EngineDesc desc;
    desc.application_name = "Omega Demo";
    desc.window = {
        .width = 1280,
        .height = 720,
        .title = desc.application_name,
        .resizable = true,
        .fullscreen = false,
    };
    desc.max_frames_in_flight = 2;

    omega::Engine engine(desc);

    engine.initialize();

    // An external model can be passed as the first argument
    // The procedural fallback lets the standalone example run without Sponza assets
    omega::ModelImporter importer;
    omega::ModelSystem models(engine.entities(), engine.hierarchy(), engine.components(), engine.graphics(), importer);
    const std::filesystem::path asset_dir = OMEGA_ASSET_DIR;
    const std::filesystem::path model_path =
        argc > 1 ? std::filesystem::path(argv[1]) : asset_dir / "models/sponza_glTF/Sponza.gltf";
    if (argc > 1 || std::filesystem::exists(model_path))
    {
        const omega::ModelHandle model = models.load(model_path);
        omega::Entity root;
        if (!models.instantiate(model, root))
            throw std::runtime_error("Failed to instantiate model");
    }
    else
    {
        auto& assets = engine.graphics().assets();
        omega::OpaqueMaterial base;
        base.base_color_factor = {0.8f, 0.45f, 0.15f, 1.0f};
        const auto base_handle = assets.create(base);

        omega::PbrOpaqueMaterial material;
        material.opaque_material = base_handle;
        material.metallic_factor = 0.2f;
        material.roughness_factor = 0.35f;
        const auto material_handle = assets.create(material);

        const auto sphere = engine.entities().create_entity();
        omega::Transform transform;
        transform.position = {4.0f, 2.0f, 0.0f};
        engine.components().add(sphere, transform);

        omega::PbrOpaqueRenderable renderable;
        renderable.mesh = engine.graphics().sphere_mesh();
        renderable.material = material_handle;
        engine.components().add(sphere, renderable);
        engine.components().add(sphere, omega::ShadowCaster{});
    }

    // Create camera
    omega::Entity camera_entity = engine.entities().create_entity();
    {
        omega::Transform transform;
        transform.position = {0.0f, 2.0f, 0.0f};
        transform.rotation = omega::Quaternion{0.70710678f, 0.0f, -0.70710678f, 0.0f};
        engine.components().add(camera_entity, transform);

        omega::PerspectiveCamera perspective_camera;
        perspective_camera.proj.aspect_ratio = static_cast<float>(engine.graphics().swapchain().width()) /
                                               static_cast<float>(engine.graphics().swapchain().height());
        perspective_camera.proj.field_of_view = omega::radians(60.0f);
        perspective_camera.proj.near_plane = 0.1f;
        perspective_camera.proj.far_plane = 100.0f;
        engine.components().add(camera_entity, perspective_camera);
    }

    // Create directional light
    omega::Entity directional_light_entity = engine.entities().create_entity();
    {
        omega::Transform transform;
        transform.rotation = omega::Quaternion{0.70710678f, -0.70710678f, 0.0f, 0.0f};
        engine.components().add(directional_light_entity, transform);

        omega::DirectionalLight directional_light;
        directional_light.color = {0.2f, 1.0f, 0.2f};
        directional_light.intensity = 1.0f;
        engine.components().add(directional_light_entity, directional_light);
        engine.components().add(directional_light_entity, omega::Atmosphere{});
        engine.components().add(directional_light_entity, omega::DirectionalShadow{});
    }

    // Create point light
    omega::Entity point_light_entity = engine.entities().create_entity();
    {
        omega::Transform transform;
        transform.position = {6.0f, 1.0f, 0.0f};
        engine.components().add(point_light_entity, transform);

        omega::PointLight point_light;
        point_light.color = {1.0f, 0.2f, 0.2f};
        point_light.intensity = 5.0f;
        point_light.range = 8.0f;
        engine.components().add(point_light_entity, point_light);
        engine.components().add(point_light_entity, omega::PointShadow{});
    }

    // Create spot light
    omega::Entity spot_light_entity = engine.entities().create_entity();
    {
        omega::Transform transform;
        transform.position = {5.0f, 1.4f, 0.0f};
        transform.rotation = omega::Quaternion{1.0f, 0.0f, 0.0f, 0.0f};
        engine.components().add(spot_light_entity, transform);

        omega::SpotLight spot_light;
        spot_light.color = {0.2f, 0.2f, 1.0f};
        spot_light.intensity = 8.0f;
        spot_light.range = 100.0f;
        spot_light.inner_angle = omega::radians(20.0f);
        spot_light.outer_angle = omega::radians(35.0f);
        engine.components().add(spot_light_entity, spot_light);
        engine.components().add(spot_light_entity, omega::SpotShadow{});
    }

    // Compose the scene renderer with full-window presentation
    auto& graphics = engine.graphics();
    auto& renderer = graphics.renderer();

    omega::ScenePresentationPipelineDesc pipeline_desc{.scene = {.camera = camera_entity,
                                                                 .camera_type = omega::CameraType::Perspective,
                                                                 .atmosphere = directional_light_entity,
                                                                 .components = engine.components(),
                                                                 .events = engine.events(),
                                                                 .transforms = engine.transforms(),
                                                                 .cameras = engine.cameras(),
                                                                 .graphics = graphics},
                                                       .scene_pipeline = std::make_unique<omega::PbrPipeline>()};

    const auto pipeline_index = renderer.pipeline_count();
    auto& pipeline = renderer.create_pipeline<omega::ScenePresentationPipeline>();
    renderer.set_active_pipeline(pipeline_index);
    renderer.setup<omega::ScenePresentationPipeline>(pipeline_desc);
    renderer.compile();

    using Clock = std::chrono::steady_clock;
    auto previous_frame_time = Clock::now();

    while (!engine.should_close())
    {
        if (!engine.start_frame())
            continue;

        engine.update();

        // The camera is application-owned
        // Keep its projection consistent with the swapchain after a window resize
        const auto width = graphics.swapchain().width();
        const auto height = graphics.swapchain().height();
        if (height != 0)
        {
            const float aspect = static_cast<float>(width) / static_cast<float>(height);
            if (auto* camera = engine.components().get<omega::PerspectiveCamera>(camera_entity);
                camera && camera->proj.aspect_ratio != aspect)
            {
                camera->proj.aspect_ratio = aspect;
                engine.components().mark_dirty<omega::PerspectiveCamera>(camera_entity);
                engine.cameras().invalidate(camera_entity, omega::CameraType::Perspective);
            }
        }

        const auto now = Clock::now();
        const float delta_time = std::chrono::duration<float>(now - previous_frame_time).count();
        previous_frame_time = now;
        pipeline.update({camera_entity, omega::CameraType::Perspective, delta_time});
        engine.render();

        engine.end_frame();
    }

    engine.wait();

    return 0;
}
