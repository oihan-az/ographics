if(TARGET omega_pbr_editor)
    add_executable(omega_editor_project_tests
        project_state_tests.cpp
        ${OMEGA_EDITOR_PROJECT_STATE_SOURCES}
        ${OMEGA_EDITOR_SCENE_TEMPLATE_SOURCES}
    )

    target_compile_features(omega_editor_project_tests PRIVATE cxx_std_20)
    target_include_directories(omega_editor_project_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
    target_link_libraries(omega_editor_project_tests PRIVATE omega_engine::omega_engine omega_importing::omega_importing omega_pbr_editor::omega_pbr_editor nlohmann_json::nlohmann_json)

    add_test(NAME omega_editor_project_tests COMMAND omega_editor_project_tests)

    add_executable(omega_project_launcher_tests
        project_launcher_tests.cpp
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/startup/project_launcher.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/project/module_selection.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/icons/icons.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/fonts.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/style.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/widgets/search_bar.cpp"
    )

    target_compile_features(omega_project_launcher_tests PRIVATE cxx_std_20)
    target_include_directories(omega_project_launcher_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
    target_link_libraries(omega_project_launcher_tests PRIVATE omega_engine::omega_engine omega_importing::omega_importing omega_pbr_editor::omega_pbr_editor imgui::imgui
        nlohmann_json::nlohmann_json
    )
    target_sources(omega_project_launcher_tests PRIVATE ${OMEGA_EDITOR_PROJECT_STATE_SOURCES} ${OMEGA_EDITOR_SCENE_TEMPLATE_SOURCES})

    add_test(NAME omega_project_launcher_tests COMMAND omega_project_launcher_tests)

endif()

add_executable(omega_editor_scene_tests
    scene_document_tests.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/scene/scene_document.cpp"
)

target_compile_features(omega_editor_scene_tests PRIVATE cxx_std_20)
target_include_directories(omega_editor_scene_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(omega_editor_scene_tests PRIVATE omega_engine::omega_engine nlohmann_json::nlohmann_json)

add_test(NAME omega_editor_scene_tests COMMAND omega_editor_scene_tests)

add_executable(omega_editor_asset_authoring_tests
    asset_authoring_tests.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/asset_authoring/asset_authoring_registry.cpp"
)

target_compile_features(omega_editor_asset_authoring_tests PRIVATE cxx_std_20)
target_include_directories(omega_editor_asset_authoring_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(omega_editor_asset_authoring_tests PRIVATE omega_engine::omega_engine nlohmann_json::nlohmann_json)

add_test(NAME omega_editor_asset_authoring_tests COMMAND omega_editor_asset_authoring_tests)

add_executable(omega_editor_asset_selection_tests
    asset_selection_tests.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/selection/asset_selection_registry.cpp"
)

target_compile_features(omega_editor_asset_selection_tests PRIVATE cxx_std_20)
target_include_directories(omega_editor_asset_selection_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(omega_editor_asset_selection_tests PRIVATE omega_engine::omega_engine)

add_test(NAME omega_editor_asset_selection_tests COMMAND omega_editor_asset_selection_tests)

add_executable(omega_editor_inspector_tests
    inspector_registry_tests.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/inspectors/inspector_registry.cpp"
)

target_compile_features(omega_editor_inspector_tests PRIVATE cxx_std_20)
target_include_directories(omega_editor_inspector_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(omega_editor_inspector_tests PRIVATE omega_engine::omega_engine)

add_test(NAME omega_editor_inspector_tests COMMAND omega_editor_inspector_tests)

add_executable(omega_editor_preview_scene_tests
    preview_scene_tests.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/rendering/preview_scene.cpp"
)

target_compile_features(omega_editor_preview_scene_tests PRIVATE cxx_std_20)
target_include_directories(omega_editor_preview_scene_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(omega_editor_preview_scene_tests PRIVATE omega_engine::omega_engine glm::glm)

add_test(NAME omega_editor_preview_scene_tests COMMAND omega_editor_preview_scene_tests)

add_executable(omega_editor_prefab_authoring_tests
    prefab_authoring_tests.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/asset_authoring/asset_authoring_registry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/asset_authoring/authorers/prefab_authoring.cpp"
)

target_compile_features(omega_editor_prefab_authoring_tests PRIVATE cxx_std_20)
target_include_directories(omega_editor_prefab_authoring_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(omega_editor_prefab_authoring_tests PRIVATE omega_engine::omega_engine nlohmann_json::nlohmann_json)

add_test(NAME omega_editor_prefab_authoring_tests COMMAND omega_editor_prefab_authoring_tests)

if(TARGET omega_pbr_editor)
    get_target_property(OMEGA_PBR_EDITOR_SOURCE_DIR omega_pbr_editor SOURCE_DIR)
    add_executable(omega_prefab_import_tests "${OMEGA_PBR_EDITOR_SOURCE_DIR}/tests/prefab_import_tests.cpp")
    target_link_libraries(omega_prefab_import_tests PRIVATE omega_pbr_editor::omega_pbr_editor omega_importing::omega_importing omega_pbr::omega_pbr)
    add_test(NAME omega_prefab_import_tests COMMAND omega_prefab_import_tests)

    add_executable(omega_assimp_import_tests "${OMEGA_PBR_EDITOR_SOURCE_DIR}/tests/assimp_import_tests.cpp")
    target_link_libraries(omega_assimp_import_tests PRIVATE omega_pbr_editor::omega_pbr_editor omega_importing::omega_importing omega_pbr::omega_pbr)
    add_test(NAME omega_assimp_import_tests COMMAND omega_assimp_import_tests)

endif()

add_executable(omega_editor_viewport_renderables_tests viewport_renderables_tests.cpp)
target_include_directories(omega_editor_viewport_renderables_tests PRIVATE ../src/rendering)
target_link_libraries(omega_editor_viewport_renderables_tests PRIVATE omega_graphics::omega_graphics)
add_test(NAME omega_editor_viewport_renderables_tests COMMAND omega_editor_viewport_renderables_tests)

add_executable(omega_editor_project_modules_tests
    project_modules_tests.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/project/project_modules.cpp"
)
target_include_directories(omega_editor_project_modules_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(omega_editor_project_modules_tests PRIVATE omega_engine::omega_engine)
add_test(NAME omega_editor_project_modules_tests COMMAND omega_editor_project_modules_tests)

add_executable(omega_editor_module_usage_tests
    module_usage_tests.cpp
    ../src/project/module_usage.cpp
    ../src/scene/scene_document.cpp
)
target_include_directories(omega_editor_module_usage_tests PRIVATE ../include)
target_link_libraries(omega_editor_module_usage_tests PRIVATE
    omega_scene::omega_scene omega_project::omega_project omega_engine_core::omega_engine_core
)
add_test(NAME omega_editor_module_usage_tests COMMAND omega_editor_module_usage_tests)

add_library(omega_editor_plugin_fixture MODULE plugin_fixture.cpp)
target_include_directories(omega_editor_plugin_fixture PRIVATE ../include)
target_link_libraries(omega_editor_plugin_fixture PRIVATE omega_engine::omega_engine)

add_executable(omega_editor_plugin_catalog_tests plugin_catalog_tests.cpp ../src/project/plugin_catalog.cpp)
target_include_directories(omega_editor_plugin_catalog_tests PRIVATE ../include)
target_link_libraries(omega_editor_plugin_catalog_tests PRIVATE
    omega_engine::omega_engine nlohmann_json::nlohmann_json ${CMAKE_DL_LIBS}
)
add_dependencies(omega_editor_plugin_catalog_tests omega_editor_plugin_fixture)
add_test(NAME omega_editor_plugin_catalog_tests
    COMMAND omega_editor_plugin_catalog_tests "$<TARGET_FILE:omega_editor_plugin_fixture>"
)
