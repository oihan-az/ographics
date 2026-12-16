#ifndef OMEGA_EDITOR_SEARCH_BAR_HPP
#define OMEGA_EDITOR_SEARCH_BAR_HPP

#include <string>

namespace omega_editor::widgets
{

// Returns true when the query changes
bool search_bar(const char* id, const char* hint, std::string& query, float width = 0.0f);

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_SEARCH_BAR_HPP
