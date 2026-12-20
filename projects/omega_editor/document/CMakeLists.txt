add_library(omega_editor_document STATIC src/scene/scene_document.cpp)
og_register(omega_editor_document)
target_include_directories(omega_editor_document PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(omega_editor_document PUBLIC omega_scene::omega_scene)
