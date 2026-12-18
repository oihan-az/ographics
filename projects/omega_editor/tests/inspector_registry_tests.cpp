#include <omega_editor/inspectors/inspector_registry.hpp>

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{

using namespace omega_editor;

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

template <typename F> void require_rejected(F action)
{
    try
    {
        action();
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    throw std::runtime_error("Expected registration to be rejected");
}

struct CustomAssetHandle
{
    uint32_t index;
    uint32_t generation;
};

void test_dispatch()
{
    InspectorRegistry registry;
    InspectorDispatcher dispatcher(registry);
    std::vector<std::string> events;
    const omega::Entity first{1, 1};
    const omega::Entity second{2, 1};
    omega::Entity camera{3, 1};
    EditorSelection selection;
    const auto asset = omega::ErasedHandle::from(CustomAssetHandle{7, 2});

    const InspectorHandler<omega::Entity> scene{.matches = {},
                                                .render =
                                                    [&](omega::Entity entity)
                                                {
                                                    events.push_back("entity:" + std::to_string(entity.index));
                                                    return true;
                                                },
                                                .reset =
                                                    [&]
                                                {
                                                    events.push_back("reset:entity");
                                                }};

    // Register the fallback first to verify priority-based routing
    registry.register_inspector<omega::Entity>("entity", scene);

    registry.register_inspector<omega::Entity>("camera",
                                               {.priority = 10,
                                                .matches = [&](omega::Entity entity) { return entity == camera; },
                                                .render =
                                                    [&](omega::Entity)
                                                {
                                                    events.push_back("camera");
                                                    return true;
                                                },
                                                .reset = {}});

    registry.register_inspector<omega::ErasedHandle>("asset", {.matches = {},
                                                               .render =
                                                                   [&](omega::ErasedHandle id)
                                                               {
                                                                   if (id != asset)
                                                                       return false;
                                                                   events.push_back("asset");
                                                                   selection.set(first);
                                                                   return true;
                                                               },
                                                               .reset = {}});

    require_rejected([&] { registry.register_inspector<omega::Entity>("entity", scene); });
    require_rejected([&] { registry.register_inspector<omega::Entity>("", scene); });
    require_rejected([&] { registry.register_inspector<omega::Entity>("missing", {}); });

    require(!dispatcher.render(selection.get()) && events.empty(), "Empty selection invoked an inspector");
    selection.set(first);
    require(dispatcher.render(selection.get()), "Entity fallback was not selected");
    require(events == std::vector<std::string>{"reset:entity", "entity:1"}, "Entity activation did not reset");
    events.clear();

    require(dispatcher.render(selection.get()), "Repeat entity render failed");
    require(events == std::vector<std::string>{"entity:1"}, "Same selection reset unnecessarily");
    events.clear();

    selection.set(second);
    require(dispatcher.render(selection.get()), "Second entity render failed");
    require(events == std::vector<std::string>{"reset:entity", "entity:2"}, "Entity change did not reset once");
    events.clear();

    selection.set(camera);
    require(dispatcher.render(selection.get()), "Camera render failed");
    require(events == std::vector<std::string>{"reset:entity", "camera"}, "Specialized inspector did not win");
    events.clear();

    // A changed match predicate can switch routes without changing the selection
    camera = {4, 1};
    require(dispatcher.render(selection.get()), "Fallback after predicate change failed");
    require(events == std::vector<std::string>{"reset:entity", "entity:3"}, "Changed route did not reset");
    events.clear();

    selection.select_asset(asset);
    require(dispatcher.render(selection.get()), "Custom asset inspector not dispatched");
    require(events == std::vector<std::string>{"reset:entity", "asset"}, "Asset transition did not reset the entity");
    require(std::get<omega::Entity>(selection.get()) == first, "Inspection navigation mutated the snapshot");
    events.clear();

    require(dispatcher.render(selection.get()), "Navigation selection not dispatched");
    require(events == std::vector<std::string>{"reset:entity", "entity:1"}, "Navigation transition failed");
    events.clear();

    selection.clear();
    require(!dispatcher.render(selection.get()), "Cleared selection rendered");
    require(events == std::vector<std::string>{"reset:entity"}, "Leaving the inspector did not reset");
    events.clear();

    selection.select_asset(CustomAssetHandle{8, 2});
    require(!dispatcher.render(selection.get()) && events.empty(), "Unavailable asset did not return empty state");
}

} // namespace

int main()
{
    try
    {
        test_dispatch();
        std::cout << "Inspector registry tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
