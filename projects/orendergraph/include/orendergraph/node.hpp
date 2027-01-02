#ifndef ORENDERGRAPH_NODE_HPP
#define ORENDERGRAPH_NODE_HPP

#include <orendergraph/resource_access.hpp>
#include <orendergraph/node_compilation_policy.hpp>
#include <orendergraph/node_execution_policy.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <string>
#include <vector>

namespace orendergraph
{

class RenderGraph;

enum class ExecutionFrequency
{
    EveryExecution,
    Once
};

class IRenderGraphNode
{
  public:
    virtual ~IRenderGraphNode() = default;

    const std::string& name() const { return m_name; }

    ExecutionFrequency execution_frequency() const { return m_exe_frec; }
    void set_execution_frequency(ExecutionFrequency exe_frec) { m_exe_frec = exe_frec; }

    // A Once node may depend on values that change between executions of the same graph
    template <typename TKeyFn> void set_execution_key(TKeyFn get_key)
    {
        using Key = std::decay_t<std::invoke_result_t<TKeyFn&, RenderGraph&>>;
        m_inputs_changed = [get_key = std::move(get_key), previous = std::optional<Key>{}](RenderGraph& graph) mutable
        {
            auto current = get_key(graph);
            if (previous && *previous == current)
                return false;
            previous = std::move(current);
            return true;
        };
    }

    // A disabled node must leave its execution key and cached state untouched
    void set_execution_condition(std::function<bool()> condition) { m_execution_condition = std::move(condition); }

    bool should_execute(RenderGraph& graph)
    {
        if (m_execution_condition && !m_execution_condition())
            return false;
        if (m_exe_frec != ExecutionFrequency::Once)
            return true;
        if (m_inputs_changed && m_inputs_changed(graph))
            reset_executed();
        return !has_executed();
    }

    bool has_executed() const { return m_executed; }
    void mark_executed() { m_executed = true; }
    void reset_executed() { m_executed = false; }

    template <typename T>
    ResourceAccess<T>& read(ResourceHandle<T> handle, typename ResourceTraits<T>::StateType state,
                            typename ResourceTraits<T>::DataType data = {})
    {
        auto access = std::make_unique<ResourceAccess<T>>(handle, state, data);
        auto& result = *access;
        m_reads.push_back(std::move(access));
        return result;
    }

    std::vector<std::unique_ptr<IResourceAccess>>& reads() { return m_reads; }
    std::vector<std::unique_ptr<IResourceAccess>>& writes() { return m_writes; }

    virtual void prepare(RenderGraph& rg) = 0;
    virtual void pre_execute(RenderGraph& rg, ogfx::CommandBuffer& cmd) = 0;
    virtual void execute(RenderGraph& rg, ogfx::CommandBuffer& cmd) = 0;
    virtual void post_execute(RenderGraph& rg, ogfx::CommandBuffer& cmd) = 0;

  protected:
    std::string m_name;
    ExecutionFrequency m_exe_frec = ExecutionFrequency::EveryExecution;
    bool m_executed{false};
    std::function<bool(RenderGraph&)> m_inputs_changed;
    std::function<bool()> m_execution_condition;

    std::vector<std::unique_ptr<IResourceAccess>> m_reads;
    std::vector<std::unique_ptr<IResourceAccess>> m_writes;
};

template <typename TContext> class RenderGraphNode : public IRenderGraphNode
{
  public:
    using TDesc = typename TContext::Desc;
    using SetupCallback = std::function<void(RenderGraph&, TDesc&)>;
    using PrepareCallback = std::function<void(RenderGraph&)>;
    using ExecuteCallback = std::function<void(RenderGraph&, ogfx::CommandBuffer&, RenderGraphNode<TContext>&)>;

    RenderGraphNode(const std::string& name, ExecutionFrequency exe_frec = ExecutionFrequency::EveryExecution);

    TContext& context();
    const TContext& context() const;

    TDesc& descriptor();
    const TDesc& descriptor() const;

    void compile(RenderGraph& graph);

    void set_prepare(PrepareCallback callback);
    void set_pre_execute(ExecuteCallback callback);
    void set_execute(ExecuteCallback callback);
    void set_post_execute(ExecuteCallback callback);

    void prepare(RenderGraph& graph) override;
    void pre_execute(RenderGraph& graph, ogfx::CommandBuffer& cmd) override;
    void execute(RenderGraph& graph, ogfx::CommandBuffer& cmd) override;
    void post_execute(RenderGraph& graph, ogfx::CommandBuffer& cmd) override;

  private:
    TContext m_ctx{};
    TDesc m_desc{};

    PrepareCallback m_custom_prepare;
    ExecuteCallback m_custom_pre_execute;
    ExecuteCallback m_custom_execute;
    ExecuteCallback m_custom_post_execute;
};

} // namespace orendergraph

#include <orendergraph/node.tpp>

#endif // ORENDERGRAPH_NODE_HPP
