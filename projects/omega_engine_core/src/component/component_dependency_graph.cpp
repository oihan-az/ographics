#include <omega/core/component/component_dependency_graph.hpp>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

namespace omega
{

void ComponentDependencyGraph::register_type(Type type, Operations operations, bool alternative)
{
    Node& node = m_nodes[type];
    if (node.registered)
        return;

    node.operations = std::move(operations);
    node.registered = true;
    node.alternative = alternative;
}

void ComponentDependencyGraph::add_dependency(Type type, Type dependency)
{
    Node& node = m_nodes[type];
    if (std::find(node.dependencies.begin(), node.dependencies.end(), dependency) != node.dependencies.end())
        return;

    if (type == dependency || reaches(dependency, type))
        throw std::logic_error("Circular component dependency");

    node.dependencies.push_back(dependency);
    m_nodes[dependency].dependants.push_back(type);
}

bool ComponentDependencyGraph::is_registered(Type type) const
{
    const Node* node = find(type);
    return node && node->registered;
}

const ComponentDependencyGraph::Node* ComponentDependencyGraph::find(Type type) const
{
    auto it = m_nodes.find(type);
    if (it == m_nodes.end())
        return nullptr;

    return &it->second;
}

bool ComponentDependencyGraph::reaches(Type from, Type target) const
{
    std::unordered_set<Type> visited;
    std::function<bool(Type)> visit = [&](Type current)
    {
        if (current == target)
            return true;

        if (!visited.insert(current).second)
            return false;

        const Node* node = find(current);

        if (!node)
            return false;

        for (Type dependency : node->dependencies)
        {
            if (visit(dependency))
                return true;
        }

        return false;
    };

    return visit(from);
}

std::vector<ComponentDependencyGraph::Type> ComponentDependencyGraph::traverse(Type type, bool reverse) const
{
    std::vector<Type> result;
    std::unordered_set<Type> visited;

    std::function<void(Type)> visit = [&](Type current)
    {
        if (!visited.insert(current).second)
            return;

        const Node* node = find(current);
        if (!node || !node->registered)
            throw std::logic_error("Component type is not registered");

        const auto& edges = reverse ? node->dependants : node->dependencies;
        for (Type next : edges)
            visit(next);

        result.push_back(current);
    };

    visit(type);

    return result;
}

std::vector<ComponentDependencyGraph::Type> ComponentDependencyGraph::dependency_order(Type type) const
{
    std::unordered_set<Type> required;

    // Discover the exact dependency closure
    // Alternative nodes are requirements, not components to construct
    std::function<void(Type)> collect = [&](Type current)
    {
        if (!required.insert(current).second)
            return;

        const Node* node = find(current);
        if (!node || !node->registered)
            throw std::logic_error("Component type is not registered");

        if (node->alternative)
            return;

        for (Type dependency : node->dependencies)
            collect(dependency);
    };

    collect(type);

    // Topologically order the required nodes
    // If a provider is also an exact dependency, it must precede
    // the alternative requirement
    std::vector<Type> result;
    std::unordered_set<Type> visited;

    std::function<void(Type)> visit = [&](Type current)
    {
        if (!required.contains(current))
            return;

        if (!visited.insert(current).second)
            return;

        const Node* node = find(current);

        for (Type dependency : node->dependencies)
            visit(dependency);

        result.push_back(current);
    };

    visit(type);

    return result;
}

std::vector<ComponentDependencyGraph::Type> ComponentDependencyGraph::removal_order(Type type) const
{
    return traverse(type, true);
}

std::vector<ComponentDependencyGraph::Type> ComponentDependencyGraph::removal_order(Type type, Entity entity) const
{
    const auto order = traverse(type, true);

    std::unordered_set<Type> removed;
    removed.insert(type);

    bool changed = true;
    while (changed)
    {
        changed = false;

        for (Type current : order)
        {
            if (removed.contains(current))
                continue;

            const Node* node = find(current);
            if (node->alternative)
            {
                const bool has_provider = std::any_of(node->dependencies.begin(), node->dependencies.end(),
                                                      [&](Type provider)
                                                      {
                                                          if (removed.contains(provider))
                                                              return false;

                                                          const Node* provider_node = find(provider);

                                                          return provider_node->operations.has(entity);
                                                      });

                if (!has_provider)
                {
                    removed.insert(current);
                    changed = true;
                }

                continue;
            }

            if (!node->operations.has(entity))
                continue;

            const bool loses_dependency = std::any_of(node->dependencies.begin(), node->dependencies.end(),
                                                      [&](Type dependency) { return removed.contains(dependency); });

            if (loses_dependency)
            {
                removed.insert(current);
                changed = true;
            }
        }
    }

    std::vector<Type> result;

    for (Type current : order)
    {
        const Node* node = find(current);
        if (!node->alternative && removed.contains(current))
            result.push_back(current);
    }

    return result;
}

std::vector<ComponentDependencyGraph::Type> ComponentDependencyGraph::unsatisfied_alternatives(Type type,
                                                                                               Entity entity) const
{
    std::vector<Type> result;

    const auto order = dependency_order(type);
    for (Type current : order)
    {
        const Node* node = find(current);
        if (!node->alternative)
            continue;

        const bool satisfied = std::any_of(node->dependencies.begin(), node->dependencies.end(),
                                           [&](Type provider)
                                           {
                                               const Node* provider_node = find(provider);
                                               return provider_node->operations.has(entity) ||
                                                      std::find(order.begin(), order.end(), provider) != order.end();
                                           });

        if (!satisfied)
            result.push_back(current);
    }

    return result;
}

} // namespace omega
