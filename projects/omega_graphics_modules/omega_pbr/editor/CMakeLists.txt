if(TARGET omega_pbr_editor)
    return()
endif()
if(NOT TARGET omega_opaque_material_editor)
    add_subdirectory("../../omega_opaque_material/editor" "omega_opaque_material")
endif()
og_resolve(omega_pbr "0.1.0")
if(NOT TARGET omega_lights_editor)
    add_subdirectory("../../omega_lights/editor" "omega_lights")
endif()
if(NOT TARGET omega_shadows_editor)
    add_subdirectory("../../omega_shadows/editor" "omega_shadows")
endif()
if(NOT TARGET omega_atmosphere_editor)
    add_subdirectory("../../omega_atmosphere/editor" "omega_atmosphere")
endif()
if(NOT TARGET omega_ibl_editor)
    add_subdirectory("../../omega_ibl/editor" "omega_ibl")
endif()
if(NOT TARGET omega_volumetric_fog_editor)
    add_subdirectory("../../omega_volumetric_fog/editor" "omega_volumetric_fog")
endif()
if(NOT TARGET omega_tone_mapping_editor)
    add_subdirectory("../../omega_tone_mapping/editor" "omega_tone_mapping")
endif()
if(NOT TARGET omega_dithering_editor)
    add_subdirectory("../../omega_dithering/editor" "omega_dithering")
endif()
if(NOT TARGET omega_pbr_surface_editor)
    add_subdirectory("../../omega_pbr_surface/editor" "omega_pbr_surface")
endif()

add_library(omega_pbr_editor STATIC)
add_library(omega_pbr_editor::omega_pbr_editor ALIAS omega_pbr_editor)
target_compile_features(omega_pbr_editor PUBLIC cxx_std_20)
target_include_directories(omega_pbr_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_pbr_editor PRIVATE
    src/pbr_editor_module.cpp
    src/rendering/create_preview_pipeline.cpp
    src/rendering/empty_shadow_data_feature.cpp
    src/rendering/pipelines/pbr_preview_pipeline.cpp
    src/rendering/providers/pbr_opaque_prefab_preview.cpp
    src/rendering/providers/pbr_opaque_preview_provider.cpp
    src/rendering/register_preview_providers.cpp
    src/rendering/static_light_data_feature.cpp
    src/scene_template/default_scene_environment.cpp
    src/scene_template/register_scene_templates.cpp
    src/scene_template/templates/basic_scene_template.cpp
    src/scene_template/templates/sponza_scene_template.cpp
    src/scene_template/templates/pbr_scene_setup.cpp
    src/scene_template/templates/intel_sponza_scene_template.cpp
    src/scene_template/templates/bistro_exterior_scene_template.cpp
    src/scene_template/templates/bistro_interior_scene_template.cpp
    src/scene_template/templates/san_miguel_scene_template.cpp
)
target_link_libraries(omega_pbr_editor PUBLIC omega_pbr::omega_pbr PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)

add_library(omega_pbr_pipeline_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_pbr_pipeline_plugin PRIVATE OMEGA_PLUGIN_FACTORY=pbr_pipeline_editor_module)
target_link_libraries(omega_pbr_pipeline_plugin PRIVATE omega_pbr_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_pbr_pipeline_plugin)
