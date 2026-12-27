#ifndef OMEGA_SCENE_PIPELINE_REGISTRY_HPP
#define OMEGA_SCENE_PIPELINE_REGISTRY_HPP

#include <omega_graphics/pipelines/scene_pipeline.hpp>

#include <any>
#include <concepts>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace omega
{

class ScenePipelineRegistry
{
  public:
    using Factory = std::unique_ptr<IScenePipeline> (*)();

    struct Entry
    {
        std::string id;
        std::string name;
        Factory factory;
    };

    void register_pipeline(std::string_view id, std::string_view name, Factory factory);

    template <std::derived_from<IScenePipeline> TPipeline>
    void register_pipeline(std::string_view id, std::string_view name)
    {
        register_pipeline(id, name, []() -> std::unique_ptr<IScenePipeline> { return std::make_unique<TPipeline>(); });
    }

    // Modules install graph builders on the owning graphics system. Builders are
    // separate from selectable scene pipelines and do not appear in the pipeline picker
    template <typename T> void register_builder(typename T::Factory factory)
    {
        const std::string id(T::id);
        if (!factory || id.empty() || !m_builders.try_emplace(id, factory).second)
            throw std::invalid_argument("Invalid or duplicate render builder: " + id);
    }

    template <typename T> typename T::Factory builder() const
    {
        const std::string id(T::id);
        const auto it = m_builders.find(id);
        if (it == m_builders.end())
            throw std::logic_error("Missing render module: " + id);
        const auto* factory = std::any_cast<typename T::Factory>(&it->second);
        if (!factory)
            throw std::logic_error("Incompatible render builder: " + id);
        return *factory;
    }

    const std::vector<Entry>& entries() const { return m_entries; }
    std::unique_ptr<IScenePipeline> create(std::string_view id, const nlohmann::json& configuration = nullptr) const;

  private:
    std::vector<Entry> m_entries;
    std::unordered_map<std::string, std::any> m_builders;
};

} // namespace omega

#endif // OMEGA_SCENE_PIPELINE_REGISTRY_HPP
