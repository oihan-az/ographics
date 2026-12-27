cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_tone_mapping VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_tone_mapping STATIC)
og_register(omega_tone_mapping)
target_include_directories(omega_tone_mapping PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_tone_mapping PRIVATE
    src/features/post_processing/auto_exposure_feature.cpp
    src/features/post_processing/dithering_feature.cpp
    src/features/post_processing/tone_mapping_feature.cpp
    src/tone_mapping_runtime.cpp
)
target_link_libraries(omega_tone_mapping PUBLIC
    omega_graphics::omega_graphics
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_tone_mapping PRIVATE glm::glm)

include(GNUInstallDirs)
include(cmake/Shaders.cmake)
get_target_property(_graphics omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_tone_mapping BACKEND VULKAN INCLUDE_DIRS "${_graphics}")
get_target_property(_shader_output omega_tone_mapping OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_tone_mapping/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_tone_mapping/shader-source")


og_install_library(omega_tone_mapping)
og_add_optional_targets()
