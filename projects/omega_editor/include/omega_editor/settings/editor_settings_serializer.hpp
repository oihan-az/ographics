#ifndef OMEGA_EDITOR_SETTINGS_SERIALIZER_HPP
#define OMEGA_EDITOR_SETTINGS_SERIALIZER_HPP

#include <omega_editor/settings/editor_settings.hpp>

namespace omega_editor
{

class EditorSettingsSerializer
{
  public:
    static EditorSettings load(const std::filesystem::path& file);
    static void save(const std::filesystem::path& file, const EditorSettings& settings);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SETTINGS_SERIALIZER_HPP
