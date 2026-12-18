#ifndef OMEGA_EDITOR_PLUGIN_CATALOG_HPP
#define OMEGA_EDITOR_PLUGIN_CATALOG_HPP

#include <omega_editor/editor_module.hpp>

#include <filesystem>
#include <memory>
#include <vector>

namespace omega_editor
{

class PluginCatalog
{
  public:
    explicit PluginCatalog(const std::filesystem::path& directory);
    ~PluginCatalog();
    PluginCatalog(const PluginCatalog&) = delete;
    PluginCatalog& operator=(const PluginCatalog&) = delete;

    std::span<const EditorModule> modules() const { return m_modules; }

  private:
    class Binary;
    std::vector<std::unique_ptr<Binary>> m_binaries;
    std::vector<EditorModule> m_modules;
};

std::filesystem::path executable_directory(const char* argv0);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PLUGIN_CATALOG_HPP
