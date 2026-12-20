#include <omega_graphics/pipelines/scene_pipeline_registry.hpp>

#include <iostream>
#include <stdexcept>

namespace
{

class TestPipeline final : public omega::IScenePipeline
{
  public:
    void configure(const nlohmann::json& authored) override { settings = authored; }
    nlohmann::json configuration() const override { return settings; }

    void build(orenderer::RenderPipeline&, const omega::ScenePipelineDesc&) override {}
    void prepare(omega::AssetUsageContext&) override {}
    void update(const omega::SceneFrameContext&) override {}
    omega::ScenePipelineOutput output() const override { return {}; }

  private:
    nlohmann::json settings;
};

void test_explicit_pipeline_registration()
{
    omega::ScenePipelineRegistry registry;
    if (!registry.entries().empty())
        throw std::runtime_error("Scene pipeline registry installed implicit pipelines");

    registry.register_pipeline<TestPipeline>("test.pipeline", "Test pipeline");
    auto first = registry.create("test.pipeline");
    const nlohmann::json authored = {{"exposure", 2}};
    auto second = registry.create("test.pipeline", authored);
    if (!first->configuration().is_null() || second->configuration() != authored)
        throw std::runtime_error("Pipeline did not receive its own authored configuration");
    if (registry.entries().size() != 1 || first.get() == second.get() || !dynamic_cast<TestPipeline*>(first.get()))
        throw std::runtime_error("Scene pipeline registration did not create independent instances");

    try
    {
        registry.register_pipeline<TestPipeline>("test.pipeline", "Duplicate");
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    throw std::runtime_error("Scene pipeline registry accepted a duplicate ID");
}

} // namespace

int main()
{
    try
    {
        test_explicit_pipeline_registration();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
