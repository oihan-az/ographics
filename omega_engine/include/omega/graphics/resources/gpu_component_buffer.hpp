#ifndef OMEGA_GPU_COMPONENT_BUFFER_HPP
#define OMEGA_GPU_COMPONENT_BUFFER_HPP

#include <omega/core/component/component_event.hpp>
#include <omega/core/entity/entity.hpp>
#include <omega/graphics/resources/gpu_dynamic_buffer.hpp>
#include <omega/graphics/resources/gpu_component_data.hpp>

#include <orendergraph/resource_handle.hpp>

#include <cstdint>
#include <vector>

namespace ogfx
{
class Buffer;
class CommandBuffer;
} // namespace ogfx

namespace orendergraph
{
class RenderGraph;
} // namespace orendergraph

namespace omega
{

class ComponentSystem;
template <typename T> class ComponentStorage;

template <typename T, typename TGpu = GpuComponentData<T>> class ComponentGpuBuffer
{
  public:
    ComponentGpuBuffer(ComponentSystem& components);

    bool create(orendergraph::RenderGraph& rg);

    template <typename Mapper>
    bool process_frame(orendergraph::RenderGraph& rg, const std::vector<ComponentEvent<T>>& events, Mapper&& mapper,
                       bool force_upload_all = false);

    template <typename Mapper> void upload_all(orendergraph::RenderGraph& rg, Mapper&& mapper);

    template <typename Mapper> void write_component(Entity entity, orendergraph::RenderGraph& rg, Mapper&& mapper);

    uint32_t size() const;

    DynamicBuffer& get_buffer();
    const DynamicBuffer& get_buffer() const;

  private:
    ComponentSystem& m_components;
    DynamicBuffer m_buffer;

    uint32_t m_size = 0;

    template <typename Mapper>
    void process_events(orendergraph::RenderGraph& rg, const std::vector<ComponentEvent<T>>& events, Mapper&& mapper);
};

} // namespace omega

#include "gpu_component_buffer.tpp"

#endif // OMEGA_GPU_COMPONENT_BUFFER_HPP
