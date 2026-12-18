add_library(omega_editor_ui STATIC)
og_register(omega_editor_ui)

target_include_directories(omega_editor_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(omega_editor_ui PUBLIC imgui::imgui)

target_sources(omega_editor_ui PRIVATE
    "src/icons/icons.cpp"
    "src/ui/fonts.cpp"
    "src/ui/style.cpp"
    "src/layout/panel.cpp"
    "src/layout/panel_slot.cpp"
    "src/layout/tabbed_panel.cpp"
    "src/layout/property_section.cpp"
    "src/widgets/component_header.cpp"
    "src/widgets/search_bar.cpp"
)
