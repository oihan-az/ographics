#ifndef OMEGA_EDITOR_FONTS_HPP
#define OMEGA_EDITOR_FONTS_HPP

#include <filesystem>

struct ImFont;

namespace omega_editor
{

namespace Fonts
{

inline constexpr float default_size = 18.0f;

void initialize(const std::filesystem::path& fonts_directory);

ImFont* regular();
ImFont* medium();
ImFont* semibold();

} // namespace EditorFonts

} // namespace omega_editor

#endif // OMEGA_EDITOR_FONTS_HPP