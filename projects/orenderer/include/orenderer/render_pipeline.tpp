#ifndef ORENDERER_RENDER_PIPELINE_TPP
#define ORENDERER_RENDER_PIPELINE_TPP

namespace orenderer
{

template <typename TFeature, typename TDesc>
TFeature& RenderPipeline::add_feature(const TDesc& desc, std::string_view name)
{
    auto feature = std::make_unique<TFeature>(desc);

    RenderFeatureContext context(m_render_graph);

    FeatureNodeRange range{};
    range.name = name.empty() ? "Feature " + std::to_string(m_features.size() + 1) : std::string(name);
    range.first_node = m_render_graph.node_count();

    feature->build(context);

    range.end_node = m_render_graph.node_count();

    auto& result = *feature;

    m_features.push_back(std::move(feature));
    m_feature_node_ranges.push_back(range);

    return result;
}

} // namespace orenderer

#endif // ORENDERER_RENDER_PIPELINE_TPP
