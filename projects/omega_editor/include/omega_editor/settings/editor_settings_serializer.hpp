#ifndef OMEGA_EDITOR_SETTINGS_SERIALIZER_HPP
#define OMEGA_EDITOR_SETTINGS_SERIALIZER_HPP

#include <omega_editor/settings/editor_settings.hpp>

#include <nlohmann/json.hpp>

namespace omega_editor
{

class EditorSettingsSerializer
{
  public:
    static omega::AssetBudget read_budget(const nlohmann::json& data);
    static nlohmann::json write_budget(const omega::AssetBudget& budget);
    static EditorSettings load(const std::filesystem::path& file);
    static void save(const std::filesystem::path& file, const EditorSettings& settings);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SETTINGS_SERIALIZER_HPP
