#pragma once
#include <omega/engine/engine.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <map>
#include <array>

namespace omega_editor
{
class AssetAuthoringRegistry
{
  public:
    explicit AssetAuthoringRegistry(omega::Engine& engine) : m_engine(engine) {}
    using Create = std::function<omega::AssetId()>;
    struct Entry
    {
        std::string name;
        Create create;
        std::function<omega::AssetId(omega::AssetId)> duplicate;
    };
    template <typename T> void register_material(std::string name, Create create = {})
    {
        m_entries.insert_or_assign(
            typeid(omega::MaterialHandle<T>),
            Entry{std::move(name), std::move(create), [this](omega::AssetId source)
                  {
                      auto& assets = m_engine.graphics().assets();
                      const auto* info = assets.inspect(source);
                      if (!info)
                          throw std::invalid_argument("Invalid material");
                      const auto handle = assets.duplicate(
                          omega::MaterialHandle<T>{source.index, source.generation},
                          {unique_name(info->options.name + " Copy"), omega::ResidencyPolicy::OnDemand});
                      const auto id = omega::AssetId::from(handle);
                      try
                      {
                          m_engine.project_assets().register_assets(std::span{&id, 1});
                      }
                      catch (...)
                      {
                          assets.destroy(handle);
                          throw;
                      }
                      return id;
                  }});
    }
    const auto& entries() const { return m_entries; }
    bool can_duplicate(std::type_index type) const { return m_entries.contains(type); }
    omega::AssetId duplicate(omega::AssetId source) const { return m_entries.at(source.type).duplicate(source); }
    std::string unique_name(std::string base) const
    {
        const auto& registry = m_engine.project_assets().registry();
        const auto used = [&](const std::string& name)
        {
            for (const auto& [id, desc] : registry.entries())
                if (const auto handle = registry.find_handle(id))
                    if (const auto* info = m_engine.graphics().assets().inspect(*handle);
                        info && info->options.name == name)
                        return true;
            return false;
        };
        auto name = base;
        for (unsigned i = 2; used(name); ++i)
            name = base + " " + std::to_string(i);
        return name;
    }

  private:
    omega::Engine& m_engine;
    std::map<std::type_index, Entry> m_entries;
};
} // namespace omega_editor
