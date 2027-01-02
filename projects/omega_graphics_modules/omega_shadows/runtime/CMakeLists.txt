cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_shadows VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_shadows STATIC)
og_register(omega_shadows)
target_include_directories(omega_shadows PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_shadows PRIVATE
    src/component_serializer/serializers/directional_shadow_serializer.cpp
    src/component_serializer/serializers/point_shadow_serializer.cpp
    src/component_serializer/serializers/shadow_caster_serializer.cpp
    src/component_serializer/serializers/shadow_settings_serializer.cpp
    src/component_serializer/serializers/spot_shadow_serializer.cpp
    src/features/shadows/shadow_data_feature.cpp
    src/features/shadows/shadow_map_gen.cpp
    src/settings_io.cpp
    src/shadows/atlas/shadow_atlas_allocator.cpp
    src/shadows/atlas/shadow_atlas_manager.cpp
    src/shadows/atlas/shadow_change_journal.cpp
    src/shadows/atlas/shadow_view_range_table.cpp
    src/shadows/shadow_cascades.cpp
    src/shadows/shadow_lod.cpp
    src/shadows_runtime.cpp
)
target_link_libraries(omega_shadows PUBLIC
    omega_graphics::omega_graphics
    omega_opaque_material::omega_opaque_material
    omega_lights::omega_lights
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_shadows PRIVATE glm::glm)

include(GNUInstallDirs)
include(cmake/Shaders.cmake)
get_target_property(_graphics_shaders omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
get_target_property(_opaque_material omega_opaque_material::omega_opaque_material OG_SHADER_SOURCE_DIR)
get_target_property(_lights omega_lights::omega_lights OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_shadows BACKEND VULKAN INCLUDE_DIRS "${_graphics_shaders}" "${_opaque_material}" "${_lights}")
get_target_property(_shader_output omega_shadows OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_shadows/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_shadows/shader-source")


og_install_library(omega_shadows)
og_add_optional_targets()
