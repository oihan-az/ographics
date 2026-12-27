cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_lights VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_lights STATIC)
og_register(omega_lights)
target_include_directories(omega_lights PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_lights PRIVATE
    src/component_serializer/serializers/directional_light_serializer.cpp
    src/component_serializer/serializers/point_light_serializer.cpp
    src/component_serializer/serializers/spot_light_serializer.cpp
    src/features/lighting/light_data_feature.cpp
    src/lights_runtime.cpp
)
target_link_libraries(omega_lights PUBLIC
    omega_graphics::omega_graphics
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_lights PRIVATE glm::glm)

include(GNUInstallDirs)
set_property(TARGET omega_lights PROPERTY OG_SHADER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_lights/shader-source")

og_install_library(omega_lights)
og_add_optional_targets()
