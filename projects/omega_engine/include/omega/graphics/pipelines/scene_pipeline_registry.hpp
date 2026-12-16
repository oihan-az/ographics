#ifndef OMEGA_SCENE_PIPELINE_REGISTRY_HPP
#define OMEGA_SCENE_PIPELINE_REGISTRY_HPP

#include <omega/graphics/pipelines/scene_pipeline.hpp>

#include <concepts>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace omega
{

inline constexpr std::string_view PBR_SCENE_PIPELINE_ID = "pbr";
inline constexpr std::string_view UNLIT_SCENE_PIPELINE_ID = "unlit";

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

    ScenePipelineRegistry();

    void register_pipeline(std::string_view id, std::string_view name, Factory factory);

    template <std::derived_from<IScenePipeline> TPipeline>
    void register_pipeline(std::string_view id, std::string_view name)
    {
        register_pipeline(id, name, []() -> std::unique_ptr<IScenePipeline> { return std::make_unique<TPipeline>(); });
    }

    const std::vector<Entry>& entries() const { return m_entries; }
    std::unique_ptr<IScenePipeline> create(std::string_view id) const;

  private:
    std::vector<Entry> m_entries;
};

} // namespace omega

#endif // OMEGA_SCENE_PIPELINE_REGISTRY_HPP
