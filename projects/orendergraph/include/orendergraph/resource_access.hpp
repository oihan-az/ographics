#ifndef ORENDERGRAPH_RESOURCE_ACCESS_HPP
#define ORENDERGRAPH_RESOURCE_ACCESS_HPP

#include <orendergraph/resource_handle.hpp>
#include <orendergraph/resource_pool_registry.hpp>

#include <cstdint>
#include <optional>
#include <typeindex>
#include <typeinfo>

namespace orendergraph
{

struct IResourceAccess
{
    virtual ~IResourceAccess() = default;

    // Unset reads are shared across all frames in flight
    std::optional<uint32_t> read_frame_slot;

    virtual uint32_t resource_id() const = 0;
    virtual std::type_index resource_type_idx() const = 0;

    virtual void set_active(bool active) = 0;
    virtual bool is_active() const = 0;

    virtual void reset_state(ResourcePoolRegistry& registry) = 0;
    virtual void update_state(ResourcePoolRegistry& registry) = 0;
    virtual void transition(ogfx::CommandBuffer& cmd, ResourcePoolRegistry& registry) = 0;
};

template <typename T> struct ResourceAccess : public IResourceAccess
{
    using Traits = ResourceTraits<T>;
    using StateType = typename Traits::StateType;
    using DataType = typename Traits::DataType;

    ResourceHandle<T> m_handle;
    StateType m_requested_state;
    DataType m_data;

    StateType m_final_state;
    bool m_update_state = false;
    bool m_active = true;

    ResourceAccess(ResourceHandle<T> handle, StateType requested_state, DataType data, StateType final_state = {},
                   bool update_state = false);

    uint32_t resource_id() const override;
    std::type_index resource_type_idx() const override;

    void set_active(bool active) override;
    bool is_active() const override;

    void reset_state(ResourcePoolRegistry& registry) override;
    void update_state(ResourcePoolRegistry& registry) override;
    void transition(ogfx::CommandBuffer& cmd, ResourcePoolRegistry& registry) override;
};

} // namespace orendergraph

#include <orendergraph/resource_access.tpp>

#endif // ORENDERGRAPH_RESOURCE_ACCESS_HPP
