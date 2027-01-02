#include <orendergraph/render_graph.hpp>

#include <optional>
#include <queue>
#include <typeindex>
#include <unordered_map>

namespace orendergraph
{

RenderGraph::RenderGraph(ogfx::PhysicalDevice& pd, ogfx::Device& device, ogfx::ResourceAllocator& resource_allocator)
    : m_physical_device(&pd),
      m_device(&device),
      m_resource_allocator(&resource_allocator),
      m_profiler(device),
      m_object_cache(pd, device)
{
}

RenderGraph::~RenderGraph()
{
    reset();
}

void RenderGraph::compile()
{
    // Build resource dependencies
    build_dependencies();

    // Determine execution order
    build_execution_order();

    // Profiling
    build_profiling_layout();
}

void RenderGraph::execute(ogfx::CommandBuffer& cmd, uint32_t frame_slot, uint64_t frame_index)
{
    cmd.reset();
    cmd.begin();

    m_profiler.begin(cmd, frame_slot, frame_index, m_profile_nodes);

    for (auto& access : m_begin_frame_transitions)
    {
        access->transition(cmd, m_registry);
    }

    for (uint32_t i = 0; i < m_execution_order.size(); ++i)
    {
        const auto& node = m_execution_order[i];

        // Earlier writers have published their revisions before their consumers check the key
        if (!node->should_execute(*this))
            continue;

        node->prepare(*this);

        m_profiler.begin_node(cmd, frame_slot, i);

        for (auto& access : node->reads())
        {
            if (!access->read_frame_slot || *access->read_frame_slot == frame_slot)
                access->transition(cmd, m_registry);
        }

        for (auto& access : node->writes())
            access->transition(cmd, m_registry);

        node->pre_execute(*this, cmd);
        node->execute(*this, cmd);
        node->post_execute(*this, cmd);

        for (auto& access : node->writes())
        {
            access->update_state(m_registry);
        }

        m_profiler.end_node(cmd, frame_slot, i);

        if (node->execution_frequency() == ExecutionFrequency::Once)
            node->mark_executed();
    }

    for (auto& access : m_end_frame_transitions)
    {
        access->transition(cmd, m_registry);
    }

    m_profiler.end(cmd, frame_slot);

    cmd.end();
}

void RenderGraph::reset()
{
    m_nodes.clear();
    m_registry.reset();
    m_object_cache.clear();
    m_profile_nodes.clear();
}

void RenderGraph::configure_profiling(uint32_t frame_count, const ogfx::TimestampProperties& properties)
{
    m_profiler.configure(frame_count, properties);
}

std::optional<RenderGraphTimings> RenderGraph::collect_timings(uint32_t frame_slot)
{
    return m_profiler.collect(frame_slot);
}

void RenderGraph::build_profiling_layout()
{
    m_profile_nodes.clear();
    m_profile_nodes.reserve(m_execution_order.size());

    std::unordered_map<const IRenderGraphNode*, uint32_t> node_indices;
    node_indices.reserve(m_nodes.size());
    for (uint32_t i = 0; i < m_nodes.size(); ++i)
    {
        node_indices.emplace(m_nodes[i].get(), i);
    }

    for (const auto* node : m_execution_order)
    {
        RenderGraphNodeTiming timing{};
        timing.node_index = node_indices.at(node);
        timing.name = node->name();
        m_profile_nodes.push_back(std::move(timing));
    }
}

void RenderGraph::add_explicit_dependency(uint32_t from, uint32_t to)
{
    if (from >= m_nodes.size() || to >= m_nodes.size())
        throw std::out_of_range("RenderGraph: Invalid node index");

    if (from == to)
        throw std::invalid_argument("RenderGraph: Node cannot depend on itself");

    const auto dependency = std::make_pair(from, to);
    if (std::find(m_explicit_dependencies.begin(), m_explicit_dependencies.end(), dependency) !=
        m_explicit_dependencies.end())
        return;

    m_explicit_dependencies.push_back(dependency);
}

void RenderGraph::add_dependency(uint32_t from, uint32_t to)
{
    if (from == to)
        return;

    auto& dependents = m_dependencies[from].dependents;

    if (std::find(dependents.begin(), dependents.end(), to) != dependents.end())
        return;

    dependents.push_back(to);
    m_dependencies[to].dependencies.push_back(from);
}

void RenderGraph::build_dependencies()
{
    m_dependencies.clear();
    m_dependencies.resize(m_nodes.size());

    struct ResourceDependency
    {
        std::optional<uint32_t> last_writer;
        std::vector<uint32_t> readers;
    };

    // Resource handles are indices into separate pools for each resource type
    using PoolDependencies = std::unordered_map<uint32_t, ResourceDependency>;
    std::unordered_map<std::type_index, PoolDependencies> resource_dependencies;

    // Add explicitly declared dependencies
    for (const auto& [from, to] : m_explicit_dependencies)
        add_dependency(from, to);

    for (uint32_t i = 0; i < m_nodes.size(); ++i)
    {
        auto& node = m_nodes[i];

        // Reads
        for (auto& access : node->reads())
        {
            auto& dependency = resource_dependencies[access->resource_type_idx()][access->resource_id()];

            if (dependency.last_writer.has_value())
            {
                add_dependency(*dependency.last_writer, i);
            }

            dependency.readers.push_back(i);
        }

        // Writes
        for (auto& access : node->writes())
        {
            auto& dependency = resource_dependencies[access->resource_type_idx()][access->resource_id()];

            if (dependency.last_writer.has_value())
            {
                add_dependency(*dependency.last_writer, i);
            }

            for (uint32_t reader : dependency.readers)
            {
                add_dependency(reader, i);
            }

            dependency.readers.clear();
            dependency.last_writer = i;
        }
    }
}

void RenderGraph::build_execution_order()
{
    m_execution_order.clear();

    std::vector<uint32_t> indegree(m_nodes.size());

    std::queue<uint32_t> ready_nodes;

    // Initialize indegrees
    for (uint32_t i = 0; i < m_nodes.size(); ++i)
    {
        indegree[i] = static_cast<uint32_t>(m_dependencies[i].dependencies.size());

        if (indegree[i] == 0)
            ready_nodes.push(i);
    }

    // Topological sort
    while (!ready_nodes.empty())
    {
        uint32_t current = ready_nodes.front();
        ready_nodes.pop();

        m_execution_order.push_back(m_nodes[current].get());

        for (uint32_t dependent : m_dependencies[current].dependents)
        {
            if (--indegree[dependent] == 0)
            {
                ready_nodes.push(dependent);
            }
        }
    }

    // Cycle detection
    if (m_execution_order.size() != m_nodes.size())
    {
        m_execution_order.clear();

        throw std::runtime_error("RenderGraph: Cyclic dependency detected.");
    }
}

}; // namespace orendergraph
