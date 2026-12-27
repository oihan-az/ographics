#ifndef OMEGA_EDITOR_COMPONENT_HEADER_HPP
#define OMEGA_EDITOR_COMPONENT_HEADER_HPP

#include <omega_editor/icons/icons.hpp>

namespace omega_editor::widgets
{

struct ComponentHeaderResult
{
    bool opened = false;
    bool remove_requested = false;
    bool reset_requested = false;
};

ComponentHeaderResult component_header(const char* label, icons::DrawIcon icon = nullptr, bool force_open = false,
                                       bool removable = true, bool* enabled = nullptr, bool resettable = false);

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_COMPONENT_HEADER_HPP
