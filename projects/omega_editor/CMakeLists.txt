cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_editor VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)
og_require_option(OMEGA_EDITOR_GRAPHICS_BACKEND VULKAN)
og_require_option(OMEGA_EDITOR_PLATFORM_BACKEND GLFW)
og_require_option(OMEGA_ENGINE_GRAPHICS_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_require_option(OMEGA_ENGINE_PLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")
og_require_option(OGFX_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_require_option(OPLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")
og_require_option(OPLATFORM_GRAPHICS_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")

if(OMEGA_EDITOR_PLUGIN_SOURCES)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()
og_require_dependencies()
og_check_target_option(omega_engine::omega_engine OG_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_check_target_option(omega_engine::omega_engine OG_PLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")
og_check_target_option(ogfx::ogfx OG_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_check_target_option(oplatform::oplatform OG_PLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")

add_executable(omega_editor main.cpp)
if(WIN32)
    set_target_properties(omega_editor PROPERTIES WIN32_EXECUTABLE TRUE)
    enable_language(RC)
    target_sources(omega_editor PRIVATE
        src/platform/windows/windows_taskbar.cpp
        src/platform/windows/omega_editor.rc
    )
    target_include_directories(omega_editor PRIVATE src/platform/windows)
    target_link_libraries(omega_editor PRIVATE ole32 shell32 propsys uuid crypt32)
endif()
add_library(omega_editor_sdk STATIC)
og_register(omega_editor_sdk)
target_link_libraries(omega_editor PRIVATE omega_editor_sdk)

og_register(omega_editor)

target_compile_definitions(
    omega_editor
    PRIVATE
        OMEGA_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_include_directories(
    omega_editor_sdk
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

set(OMEGA_EDITOR_PROJECT_STATE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/settings/editor_settings_serializer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/settings/editor_storage_paths.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/project/recent_projects.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/project/project_modules.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/startup/project_startup.cpp"
)

set(OMEGA_EDITOR_SCENE_TEMPLATE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scene_template/scene_template_registry.cpp"
)

target_sources(omega_editor_sdk PRIVATE
    ${OMEGA_EDITOR_SCENE_TEMPLATE_SOURCES}
    "src/rendering/highlight_draw_list.cpp"
    "src/asset_authoring/asset_authoring_registry.cpp"
    "src/material_editor/material_editor_registry.cpp"
)

target_sources(
    omega_editor
    PRIVATE
        ${OMEGA_EDITOR_PROJECT_STATE_SOURCES}
        "src/editor.cpp"
        "src/inspectors/inspector_registry.cpp"
        "src/inspectors/register_inspectors.cpp"
        "src/inspectors/asset_inspector.cpp"
        "src/selection/asset_selection_registry.cpp"
        "src/selection/register_asset_selection_handlers.cpp"
        "src/selection/handlers/mesh_selection_handler.cpp"
        "src/selection/handlers/texture_selection_handler.cpp"
        "src/selection/handlers/prefab_selection_handler.cpp"
        "src/selection/handlers/material_selection_handler.cpp"
        "src/scene/scene_dialog.cpp"
        "src/rendering/editor_pipeline.cpp"
        "src/rendering/register_viewport_pipelines.cpp"
        "src/rendering/viewport_mesh_feature.cpp"
        "src/rendering/ui_feature.cpp"

        "src/layout/camera_viewport.cpp"
        "src/layout/viewport_toolbar.cpp"
        "src/panels/hierarchy_panel.cpp"
        "src/panels/inspector_panel.cpp"
        "src/inspectors/entity_inspector.cpp"
        "src/inspectors/material_inspector.cpp"
        "src/inspectors/texture_inspector.cpp"
        "src/inspectors/editor_camera_inspector.cpp"
        "src/panels/render_features_panel.cpp"
        "src/panels/performance_panel.cpp"
        "src/panels/asset_browser_panel.cpp"
        "src/panels/asset_browser_folders.cpp"
        "src/panels/asset_browser_textures.cpp"
        "src/panels/asset_browser_materials.cpp"
        "src/panels/asset_browser_prefabs.cpp"
        "src/inspectors/prefab_inspector.cpp"

        "src/gizmos/transform_gizmo.cpp"
        "src/camera/editor_camera_controller.cpp"
        "src/console/console_log.cpp"
        "src/panels/console_panel.cpp"
        "src/recording/camera_track.cpp"
        "src/recording/video_encoder.cpp"
        "src/recording/live_video.cpp"
        "src/recording/ffmpeg_tool.cpp"
        "src/panels/recording_panel.cpp"

        "src/component_editor/component_editor_registry.cpp"
        "src/component_editor/register_component_editors.cpp"
        "src/component_editor/editors/orthogonal_camera_editor.cpp"
        "src/component_editor/editors/perspective_camera_editor.cpp"
        "src/component_editor/editors/transform_editor.cpp"

        "src/render_feature_editor/render_feature_editor_registry.cpp"

        "src/asset_authoring/register_asset_authoring.cpp"
        "src/asset_authoring/authorers/prefab_authoring.cpp"


        "src/layout/status_bar.cpp"
        "src/panels/asset_browser_meshes.cpp"
        "src/inspectors/mesh_inspector.cpp"


        "src/widgets/asset_browser.cpp"
 
        "src/widgets/asset_inspection.cpp"
        "src/panels/asset_settings_panel.cpp"
        "src/layout/title_bar.cpp"
        "src/layout/main_menu_bar.cpp"
        "src/component_highlight/component_highlight_registry.cpp"
        "src/component_highlight/highlights/renderable_highlight.cpp"
        "src/component_highlight/register_component_highlights.cpp"
        "src/rendering/selection_highlight_feature.cpp"
        "src/component_highlight/highlights/camera_highlight.cpp"
        "src/layout/viewport_overlay_settings.cpp"
        "src/layout/viewport_snap_settings.cpp"
        "src/rendering/ui_only_pipeline.cpp"
        "src/startup/splash_screen.cpp"
        "src/layout/viewport_icons.cpp"
        "src/layout/window_icons.cpp"
        "src/inspectors/camera_icons.cpp"
        "src/widgets/asset_icons.cpp"
        "src/component_editor/component_icons.cpp"
        "src/project/project_icons.cpp"
        "src/layout/action_icons.cpp"
        "src/startup/project_launcher.cpp"
        "src/editor_application.cpp"
        "src/project/plugin_catalog.cpp"
        "src/project/module_usage.cpp"
        "src/project/module_selection.cpp"
)

find_package(imgui CONFIG REQUIRED)
add_subdirectory(ui)
add_subdirectory(imgui)
add_subdirectory(preview)
add_subdirectory(document)
find_package(imguizmo CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(
    omega_editor
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
        orendergraph::orendergraph
        orenderer::orenderer
        omega_engine_core::omega_engine_core
        omega_ecs::omega_ecs
        omega_serialization::omega_serialization
        omega_scene::omega_scene
        omega_graphics::omega_graphics
        omega_project::omega_project
        omega_engine::omega_engine
        omega_importing::omega_importing
        omega_editor_imgui
        omega_editor_document
        imguizmo::imguizmo
        nlohmann_json::nlohmann_json
)

target_precompile_headers(
    omega_editor
    PRIVATE
        <imgui.h>

        <cstdint>
        <vector>
        <array>
        <memory>
        <string>
        <string_view>
        <unordered_map>
        <functional>
        <optional>
        <algorithm>
        <cmath>
        <utility>
)

find_package(glm CONFIG REQUIRED)
find_package(Threads REQUIRED)
target_link_libraries(omega_editor_sdk PUBLIC omega_engine::omega_engine omega_editor_ui omega_editor_preview glm::glm)
target_link_libraries(omega_editor PRIVATE glm::glm Threads::Threads ${CMAKE_DL_LIBS})

include(cmake/Shaders.cmake)
og_compile_shaders(omega_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")

function(omega_stage_editor_plugin target)
    set(_output "${omega_editor_BINARY_DIR}/$<CONFIG>/modules/${target}")
    set_target_properties(${target} PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS OFF
        LIBRARY_OUTPUT_DIRECTORY "${_output}"
        RUNTIME_OUTPUT_DIRECTORY "${_output}"
    )
    file(GENERATE OUTPUT "${_output}/module.omega-plugin.json"
        CONTENT "{\n  \"binary\": \"$<TARGET_FILE_NAME:${target}>\"\n}\n")
    add_dependencies(omega_editor ${target})
endfunction()

foreach(_source IN LISTS OMEGA_EDITOR_PLUGIN_SOURCES)
    string(SHA256 _identity "${_source}")
    add_subdirectory("${_source}" "${CMAKE_CURRENT_BINARY_DIR}/plugins/${_identity}")
endforeach()

og_add_optional_targets()
