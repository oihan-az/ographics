cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_pbr_surface VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_pbr_surface STATIC)
og_register(omega_pbr_surface)
target_include_directories(omega_pbr_surface PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_pbr_surface PRIVATE
    src/asset_serializer/serializers/pbr_opaque_material_asset_persistence.cpp
    src/asset_serializer/serializers/pbr_opaque_material_serializer.cpp
    src/component_serializer/serializers/pbr_opaque_renderable_serializer.cpp
    src/features/geometry/pbr_item_provider.cpp
    src/features/geometry/pbr_opaque_feature.cpp
    src/pbr_surface_runtime.cpp
)
target_link_libraries(omega_pbr_surface PUBLIC
    omega_graphics::omega_graphics
    omega_opaque_material::omega_opaque_material
    omega_lights::omega_lights
    omega_shadows::omega_shadows
    omega_ibl::omega_ibl
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_pbr_surface PRIVATE glm::glm)

include(GNUInstallDirs)
include(cmake/Shaders.cmake)
get_target_property(_graphics omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
get_target_property(_opaque_material omega_opaque_material::omega_opaque_material OG_SHADER_SOURCE_DIR)
get_target_property(_lights omega_lights::omega_lights OG_SHADER_SOURCE_DIR)
get_target_property(_shadows omega_shadows::omega_shadows OG_SHADER_SOURCE_DIR)
get_target_property(_ibl omega_ibl::omega_ibl OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_pbr_surface BACKEND VULKAN INCLUDE_DIRS "${_graphics}" "${_opaque_material}" "${_lights}" "${_shadows}" "${_ibl}")
get_target_property(_shader_output omega_pbr_surface OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_pbr_surface/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_pbr_surface/shader-source")


og_install_library(omega_pbr_surface)
og_add_optional_targets()
