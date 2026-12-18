#ifndef OMEGA_EDITOR_FONTS_HPP
#define OMEGA_EDITOR_FONTS_HPP

#include <filesystem>

struct ImFont;

namespace omega_editor
{

namespace fonts
{

inline constexpr float default_size = 18.0f;

void initialize(const std::filesystem::path& fonts_directory);

void set_fonts(ImFont* regular, ImFont* medium, ImFont* semibold);

ImFont* regular();
ImFont* medium();
ImFont* semibold();

class ScopedFont
{
  public:
    explicit ScopedFont(ImFont* font, float size = 0.0f);

    ~ScopedFont();

    ScopedFont(const ScopedFont&) = delete;
    ScopedFont& operator=(const ScopedFont&) = delete;

    ScopedFont(ScopedFont&&) = delete;
    ScopedFont& operator=(ScopedFont&&) = delete;
};

} // namespace fonts

} // namespace omega_editor

#endif // OMEGA_EDITOR_FONTS_HPP
