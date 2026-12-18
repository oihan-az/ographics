#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

namespace omega_editor
{

namespace
{

ImFont* regular_font = nullptr;
ImFont* medium_font = nullptr;
ImFont* semibold_font = nullptr;

ImFont* load_font(const std::filesystem::path& path, float size)
{
    if (!std::filesystem::exists(path))
        return nullptr;

    ImFontConfig config{};

    config.OversampleH = 2;
    config.OversampleV = 1;
    config.PixelSnapH = true;
    config.RasterizerMultiply = 1.0f;

    return ImGui::GetIO().Fonts->AddFontFromFileTTF(path.string().c_str(), size, &config);
}

} // namespace

namespace fonts
{

void initialize(const std::filesystem::path& fonts_directory)
{
    ImGuiIO& io = ImGui::GetIO();

    regular_font = load_font(fonts_directory / "NotoSans-Regular.ttf", default_size);
    medium_font = load_font(fonts_directory / "NotoSans-Medium.ttf", default_size);
    semibold_font = load_font(fonts_directory / "NotoSans-SemiBold.ttf", default_size);

    // Fallback if the font resources are unavailable
    if (!regular_font)
        regular_font = io.Fonts->AddFontDefault();

    if (!medium_font)
        medium_font = regular_font;

    if (!semibold_font)
        semibold_font = regular_font;

    io.FontDefault = regular_font;

#if IMGUI_VERSION_NUM >= 19200
    ImGuiStyle& style = ImGui::GetStyle();

    style.FontSizeBase = default_size;
    style.FontScaleMain = 1.0f;
    style.FontScaleDpi = 1.0f;
#endif // IMGUI_VERSION_NUM >= 19200
}

void set_fonts(ImFont* regular, ImFont* medium, ImFont* semibold)
{
    regular_font = regular;
    medium_font = medium;
    semibold_font = semibold;
}

ImFont* regular()
{
    return regular_font;
}

ImFont* medium()
{
    return medium_font;
}

ImFont* semibold()
{
    return semibold_font;
}

ScopedFont::ScopedFont(ImFont* font, float size)
{
    ImGui::PushFont(font, size);
}

ScopedFont::~ScopedFont()
{
    ImGui::PopFont();
}

} // namespace fonts

} // namespace omega_editor
