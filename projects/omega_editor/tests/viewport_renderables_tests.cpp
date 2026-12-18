#include "viewport_renderables.hpp"

#include <omega/core/event/event_system.hpp>

#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{

struct TestRenderableA : omega::Renderable
{
};

struct TestRenderableB : omega::Renderable
{
};

} // namespace

namespace omega
{

template <> struct ComponentBases<TestRenderableA>
{
    using Types = TypeList<Renderable>;
};

template <> struct ComponentBases<TestRenderableB>
{
    using Types = TypeList<Renderable>;
};

} // namespace omega

int main()
{
    try
    {
        omega::EventSystem events;
        omega::EntitySystem entities(events);
        omega::ComponentSystem components(events, entities);

        const auto plain = entities.create_entity();
        const auto custom = entities.create_entity();
        const auto other = entities.create_entity();
        const auto ignored = entities.create_entity();
        components.add(plain, omega::Renderable{{1, 0}});
        components.add(custom, TestRenderableA{{{2, 0}}});
        components.add(custom, TestRenderableB{{{3, 0}}});
        components.add(ignored, TestRenderableA{{{4, 0}}});

        events.swap_all_buffers();
        entities.update();
        components.update();
        entities.destroy_entity(ignored);

        std::vector<std::pair<omega::Entity, omega::MeshHandle>> visible;
        omega_editor::for_each_viewport_renderable(entities, components,
                                                   [&](omega::Entity entity, const omega::Renderable& renderable)
                                                   { visible.emplace_back(entity, renderable.mesh); });

        const std::array expected{
            std::pair{plain, omega::MeshHandle{1, 0}},
            std::pair{custom, omega::MeshHandle{2, 0}},
            std::pair{custom, omega::MeshHandle{3, 0}},
        };
        if (visible.size() != expected.size() || !std::is_permutation(visible.begin(), visible.end(), expected.begin()))
            throw std::runtime_error("Viewport did not enumerate each live mesh renderable once");

        if (!entities.is_alive(other))
            throw std::runtime_error("Expected a live entity without a renderable");

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
