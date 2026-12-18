#include <omega_editor/selection/asset_selection_registry.hpp>
#include <omega_editor/selection/selection.hpp>

#include <iostream>
#include <stdexcept>
#include <string>

namespace
{

using namespace omega_editor;

struct CustomHandle
{
    uint32_t index;
    uint32_t generation;
};

struct OtherHandle
{
    uint32_t index;
    uint32_t generation;
};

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

void test_selection()
{
    EditorSelection selection;
    require(std::holds_alternative<std::monostate>(selection.get()), "Initial selection is not empty");

    const omega::Entity entity{8, 3};
    selection.set(entity);
    require(!selection.asset() && std::get<omega::Entity>(selection.get()) == entity, "Entity selection lost");

    const CustomHandle handle{8, 3};
    const auto id = omega::ErasedHandle::from(handle);
    selection.select_asset(handle);
    require(selection.asset() && *selection.asset() == id, "Asset identity was not preserved");
    const auto selected = selection.asset<CustomHandle>();
    require(selected && selected->index == 8 && selected->generation == 3, "Typed access lost handle fields");
    require(!selection.asset<OtherHandle>(), "Typed access accepted a different handle type");

    selection.select_asset(omega::ErasedHandle::from(OtherHandle{8, 3}));
    require(selection.asset<OtherHandle>() && !selection.asset<CustomHandle>(), "Erased selection failed");
    selection.clear();
    require(!selection.asset() && std::holds_alternative<std::monostate>(selection.get()), "Selection did not clear");
}

void test_dispatch()
{
    EditorSelection selection;
    AssetSelectionRegistry registry;
    const CustomHandle handle{8, 3};
    const auto id = omega::ErasedHandle::from(handle);
    const auto stale = omega::ErasedHandle::from(CustomHandle{8, 2});
    const auto other = omega::ErasedHandle::from(OtherHandle{8, 3});
    int inspections = 0;
    int navigations = 0;
    bool alive = true;

    const AssetSelectionHandler<CustomHandle> handler{
        .is_valid = [&](CustomHandle h) { return alive && h.index == 8 && h.generation == 3; },
        .display_name = [](CustomHandle) { return std::string("Custom asset"); },
        .inspect =
            [&](CustomHandle h)
        {
            require(h.generation == 3, "Inspection received the wrong generation");
            ++inspections;
            selection.clear(); // Inspection can navigate to a different object
        },
        .navigate =
            [&](CustomHandle h)
        {
            selection.select_asset(h);
            ++navigations;
            return true;
        }};

    registry.register_handler<CustomHandle>(handler);
    require_rejected([&] { registry.register_handler<CustomHandle>(handler); });
    require_rejected([&] { registry.register_handler<OtherHandle>({}); });
    require(registry.is_valid(id) && registry.display_name(id) == "Custom asset", "Custom type was not recognized");
    require(!registry.is_valid(other) && !registry.inspect(other) && !registry.navigate(other),
            "An unregistered type was dispatched");
    require(!registry.is_valid(stale) && registry.display_name(stale).empty() && !registry.inspect(stale) &&
                !registry.navigate(stale),
            "A stale handle was dispatched");

    require(registry.navigate(id) && navigations == 1 && selection.asset<CustomHandle>(), "Navigation failed");
    const auto snapshot = *selection.asset();
    require(registry.inspect(snapshot) && inspections == 1 && !selection.asset(),
            "Inspection could not safely change selection");

    alive = false;
    require(!registry.is_valid(id) && !registry.inspect(id) && !registry.navigate(id), "Destroyed asset dispatched");
    require(inspections == 1 && navigations == 1, "Invalid asset invoked callbacks");

    registry.register_handler(typeid(OtherHandle),
                              {.is_valid = [other](omega::ErasedHandle value) { return value == other; },
                               .display_name = [](omega::ErasedHandle) { return std::string("Other asset"); },
                               .inspect = [&](omega::ErasedHandle) { ++inspections; },
                               .navigate = {}});
    require(registry.inspect(other) && registry.display_name(other) == "Other asset" && !registry.navigate(other),
            "Runtime handler or optional navigation failed");
    require(inspections == 2 && navigations == 1, "Runtime handler dispatched incorrectly");
}

} // namespace

int main()
{
    try
    {
        test_selection();
        test_dispatch();
        std::cout << "Asset selection tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
