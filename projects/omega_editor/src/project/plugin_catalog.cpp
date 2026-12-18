#include <omega_editor/project/plugin_catalog.hpp>
#include <omega_editor/editor_plugin.hpp>
#include <omega/core/filesystem/path.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)
#include <windows.h>
#else
#include <dlfcn.h>
#endif // _WIN32

namespace omega_editor
{

class PluginCatalog::Binary
{
  public:
    explicit Binary(const std::filesystem::path& path)
    {
        if (!std::filesystem::is_regular_file(path))
            throw std::runtime_error("Plugin binary missing: " + path.string());

#ifdef _WIN32
        m_handle = LoadLibraryExW(std::filesystem::absolute(path).c_str(), nullptr,
                                  LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if (!m_handle)
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(),
                                    "Could not load plugin " + path.string());
#else
        m_handle = dlopen(std::filesystem::absolute(path).c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!m_handle)
            throw std::runtime_error("Could not load plugin " + path.string() + ": " + dlerror());
#endif // _WIN32
    }

    ~Binary()
    {
#ifdef _WIN32
        FreeLibrary(m_handle);
#else
        dlclose(m_handle);
#endif // _WIN32
    }

    Binary(const Binary&) = delete;
    Binary& operator=(const Binary&) = delete;

    template <typename Query> Query query(const char* symbol) const
    {
#ifdef _WIN32
        auto address = GetProcAddress(m_handle, symbol);
#else
        auto address = dlsym(m_handle, symbol);
#endif // _WIN32
        if (!address)
            throw std::runtime_error(std::string("Plugin entry point missing: ") + symbol);

        return reinterpret_cast<Query>(address);
    }

  private:
#ifdef _WIN32
    HMODULE m_handle{};
#else
    void* m_handle{};
#endif // _WIN32
};

PluginCatalog::PluginCatalog(const std::filesystem::path& directory)
{
    if (!std::filesystem::exists(directory))
        return;

    std::vector<std::filesystem::path> paths;
    for (const auto& entry : std::filesystem::directory_iterator(directory))
    {
        if (!entry.is_directory())
            continue;
        const auto manifest = entry.path() / "module.omega-plugin.json";
        if (std::filesystem::is_regular_file(manifest))
            paths.push_back(manifest);
    }
    std::ranges::sort(paths);

    m_binaries.reserve(paths.size());
    m_modules.reserve(paths.size());
    for (const auto& path : paths)
    {
        try
        {
            std::ifstream input(path);
            const auto manifest = nlohmann::json::parse(input);
            const auto name = omega::path_from_utf8(manifest.at("binary").get<std::string>());
#ifdef _WIN32
            constexpr auto extension = ".dll";
#else
            constexpr auto extension = ".so";
#endif // _WIN32
            if (name != name.filename() || name.extension() != extension)
                throw std::runtime_error("Expected a plugin binary filename");

            auto binary = std::make_unique<Binary>(path.parent_path() / name);
            const auto query = binary->query<EditorPluginQuery>(editor_plugin_query_symbol);
            EditorModule module{};
            if (!query(editor_plugin_abi, &module))
                throw std::runtime_error("Incompatible Editor plugin ABI");
            if (module.runtime.id.empty() || !module.runtime.register_types)
                throw std::runtime_error("Invalid Editor plugin descriptor");
            if (std::ranges::any_of(m_modules,
                                    [&](const auto& entry) { return entry.runtime.id == module.runtime.id; }))
                throw std::runtime_error("Duplicate module ID: " + std::string(module.runtime.id));

            m_modules.push_back(module);
            m_binaries.push_back(std::move(binary));
        }
        catch (const std::exception& error)
        {
            std::cerr << "Could not load module " << path.string() << ": " << error.what() << '\n';
        }
    }
}

PluginCatalog::~PluginCatalog() = default;

std::filesystem::path executable_directory(const char* argv0)
{
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    const auto size = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (size == 0 || size >= path.size())
        throw std::runtime_error("Could not resolve the editor executable path");
    path.resize(size);
    return std::filesystem::path(path).parent_path();
#else
    std::error_code error;
    const auto path = std::filesystem::read_symlink("/proc/self/exe", error);
    return error ? std::filesystem::absolute(argv0).parent_path() : path.parent_path();
#endif // _WIN32
}

} // namespace omega_editor
