#include <omega/graphics/pipelines/scene_pipeline_registry.hpp>
#include <omega/graphics/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega/graphics/pipelines/unlit_pipeline/unlit_pipeline.hpp>

#include <algorithm>
#include <stdexcept>

namespace omega
{

ScenePipelineRegistry::ScenePipelineRegistry()
{
    register_pipeline<PbrPipeline>(PBR_SCENE_PIPELINE_ID, "PBR");
    register_pipeline<UnlitPipeline>(UNLIT_SCENE_PIPELINE_ID, "Unlit");
}

void ScenePipelineRegistry::register_pipeline(std::string_view id, std::string_view name, Factory factory)
{
    if (id.empty() || name.empty() || !factory)
        throw std::invalid_argument("Invalid scene pipeline registration");

    const auto existing =
        std::find_if(m_entries.begin(), m_entries.end(), [id](const Entry& entry) { return entry.id == id; });
    if (existing != m_entries.end())
        throw std::invalid_argument("Scene pipeline already registered: " + std::string(id));

    m_entries.push_back({std::string(id), std::string(name), factory});
}

std::unique_ptr<IScenePipeline> ScenePipelineRegistry::create(std::string_view id) const
{
    const auto entry =
        std::find_if(m_entries.begin(), m_entries.end(), [id](const Entry& entry) { return entry.id == id; });
    if (entry == m_entries.end())
        throw std::invalid_argument("Unknown scene pipeline: " + std::string(id));

    auto pipeline = entry->factory();
    if (!pipeline)
        throw std::logic_error("Scene pipeline factory returned null: " + std::string(id));

    return pipeline;
}

} // namespace omega
