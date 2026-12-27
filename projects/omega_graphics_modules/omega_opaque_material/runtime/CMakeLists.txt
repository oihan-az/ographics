cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_opaque_material VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_opaque_material STATIC)
og_register(omega_opaque_material)
target_include_directories(omega_opaque_material PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_opaque_material PRIVATE
    src/opaque_material_runtime.cpp
    src/asset_serializer/serializers/opaque_material_asset_persistence.cpp
    src/asset_serializer/serializers/opaque_material_serializer.cpp
)
target_link_libraries(omega_opaque_material PUBLIC
    omega_graphics::omega_graphics
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_opaque_material PRIVATE glm::glm)

include(GNUInstallDirs)
set_property(TARGET omega_opaque_material PROPERTY OG_SHADER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_opaque_material/shader-source")

og_install_library(omega_opaque_material)
og_add_optional_targets()
