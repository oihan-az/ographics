#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>

#include <omega/core/filesystem/temporary_directory.hpp>

#include <filesystem>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

template <typename T> void require_failure(T&& callback)
{
    try
    {
        callback();
    }
    catch (const std::exception&)
    {
        return;
    }
    throw std::runtime_error("Expected operation to fail");
}

template <int Tag> struct Handle
{
    uint32_t index;
    uint32_t generation;
};

using Leaf = Handle<1>;
using Root = Handle<2>;

struct Asset
{
    std::string name;
    int references = 0;
};

template <typename T> struct Store
{
    std::map<uint32_t, Asset> assets;
    uint32_t next = 1;
    bool fail_retain = false;
    std::vector<omega::ErasedHandle>& destroyed;

    T create(std::string name)
    {
        const auto index = next++;
        assets.emplace(index, Asset{std::move(name)});
        return {index, 1};
    }

    omega::AssetSerializer<T> serializer()
    {
        omega::AssetSerializer<T> serializer;
        serializer.inspect = [this](T handle) -> std::optional<omega::AssetRuntimeState>
        {
            const auto it = assets.find(handle.index);
            if (it == assets.end() || handle.generation != 1)
                return std::nullopt;
            return omega::AssetRuntimeState{it->second.name};
        };
        serializer.rename = [this](T handle, std::string name)
        {
            assets.at(handle.index).name = std::move(name);
            return true;
        };
        serializer.retain = [this](T handle)
        {
            if (fail_retain)
                return false;
            ++assets.at(handle.index).references;
            return true;
        };
        serializer.release = [this](T handle)
        {
            --assets.at(handle.index).references;
        };
        serializer.dependencies = [](const nlohmann::json&)
        {
            return std::vector<omega::PersistentAssetId>{};
        };
        serializer.capture = [](T, const omega::PersistentAssetDesc*, bool, const omega::AssetSerializationContext&)
        {
            return nlohmann::json::object();
        };
        serializer.restore = [this](const omega::PersistentAssetDesc& desc, const omega::PersistentAssetRegistry&)
        {
            return create(desc.name);
        };
        serializer.finalize = [](T, const omega::PersistentAssetDesc&) {};
        serializer.reset = [](T) {};
        serializer.destroy = [this](T handle)
        {
            destroyed.push_back(omega::ErasedHandle::from(handle));
            assets.erase(handle.index);
        };
        return serializer;
    }
};

void test_authoring()
{
    using namespace omega_editor;
    using omega::ErasedHandle;

    omega::TemporaryDirectory temporary;
    const auto directory = temporary.path() / "Assets";
    std::filesystem::create_directories(directory);

    std::vector<ErasedHandle> destroyed;
    destroyed.reserve(16);
    Store<Leaf> leaves{.destroyed = destroyed};
    Store<Root> roots{.destroyed = destroyed};
    omega::AssetSerializationRegistry serializers;
    serializers.register_serializer<Leaf>("test.leaf", leaves.serializer());
    serializers.register_serializer<Root>("test.root", roots.serializer());

    omega::ProjectAssetSystem project(serializers);
    AssetAuthoringRegistry registry(project, serializers);
    registry.register_type<Leaf>(
        "Leaf",
        {.create = [&](AssetAuthoringContext& context)
         { return context.create<Leaf>("Asset", [&](std::string name) { return leaves.create(std::move(name)); }); },
         .duplicate =
             [&](AssetAuthoringContext& context, Leaf, std::string name)
         {
             return context.create<Leaf>(std::move(name),
                                         [&](std::string unique) { return leaves.create(std::move(unique)); });
         }});

    bool fail_factory = false;
    bool return_existing = false;
    ErasedHandle first;
    registry.register_type<Root>("Root", {.create = [&](AssetAuthoringContext& context)
                                          {
                                              // Both assets deliberately request the same name
                                              context.create<Leaf>("Asset", [&](std::string name)
                                                                   { return leaves.create(std::move(name)); });
                                              if (fail_factory)
                                                  throw std::runtime_error("Injected factory failure");
                                              if (return_existing)
                                                  return Root{first.index, first.generation};
                                              return context.create<Root>("Asset", [&](std::string name)
                                                                          { return roots.create(std::move(name)); });
                                          }});

    require_failure([&] { registry.create(typeid(Leaf)); });
    require(leaves.assets.empty(), "Creation without a project mutated the store");
    project.open(directory);

    const auto leaf = registry.create(typeid(Leaf));
    require(project.is_pending(leaf) && project.has_changes(), "Creation did not stage a project asset");
    require(leaves.assets.at(leaf.index).references == 1, "Project did not retain authored asset");
    registry.rename(leaf, "Renamed");
    const auto second = registry.create(typeid(Leaf));
    require(leaves.assets.at(second.index).name == "Asset", "Name generation ignored an unsaved rename");

    first = registry.create(typeid(Root));
    require(roots.assets.at(first.index).name == "Asset 3", "Staged dependency name was not reserved");
    require(project.registry().entries().size() == 4, "Batch registration did not include dependency");
    require(!registry.can_duplicate(first), "Create-only type advertised duplication");
    require_failure([&] { registry.duplicate(first); });

    const auto duplicate = registry.duplicate(leaf);
    const auto duplicate2 = registry.duplicate(leaf);
    require(leaves.assets.at(duplicate.index).name == "Renamed Copy" &&
                leaves.assets.at(duplicate2.index).name == "Renamed Copy 2",
            "Duplicate names were not unique");
    const auto internal = ErasedHandle::from(leaves.create("Internal"));
    require(!registry.can_edit(internal) && !registry.can_duplicate(internal), "Internal asset was editable");
    require_failure([&] { registry.rename(internal, "Bad"); });

    const auto before = project.registry().entries().size();
    const auto leaf_count = leaves.assets.size();
    const auto root_count = roots.assets.size();

    fail_factory = true;
    require_failure([&] { registry.create(typeid(Root)); });
    fail_factory = false;
    require(leaves.assets.size() == leaf_count && destroyed.size() == 1, "Factory failure leaked a dependency");

    return_existing = true;
    require_failure([&] { registry.create(typeid(Root)); });
    return_existing = false;
    require(roots.assets.contains(first.index) && destroyed.size() == 2, "Authoring destroyed an existing root");

    roots.fail_retain = true;
    require_failure([&] { registry.create(typeid(Root)); });
    roots.fail_retain = false;
    require(leaves.assets.size() == leaf_count && roots.assets.size() == root_count,
            "Registration failure leaked assets");
    require(project.registry().entries().size() == before, "Failed registration changed the project");
    require(destroyed.size() == 4 && destroyed[2].type == typeid(Root) && destroyed[3].type == typeid(Leaf),
            "Rollback did not destroy the dependent before its dependency");

    project.save();
    require(!project.has_changes(), "Authored project did not save");

    omega::PersistentAssetRegistry saved;
    saved.load(directory);
    require(saved.entries().size() == before, "Authored assets were not persisted");
}

void test_unnamed_asset_rename()
{
    using namespace omega;
    using namespace omega_editor;

    TemporaryDirectory temporary;
    std::vector<ErasedHandle> destroyed;
    Store<Leaf> store{.destroyed = destroyed};
    AssetSerializationRegistry serializers;
    serializers.register_serializer<Leaf>("test.leaf", store.serializer());
    ProjectAssetSystem project(serializers);
    project.open(temporary.path());
    AssetAuthoringRegistry registry(project, serializers);
    std::function<bool(bool)> replay;
    registry.set_rename_history([&](auto edit) { replay = std::move(edit); });

    for (const std::string previous : {"", "  "})
    {
        const auto asset = ErasedHandle::from(store.create(previous));
        const auto id = project.persist(asset);
        registry.rename(asset, "Named");
        require(replay && project.has_changes(), "Naming an asset did not enter history");
        require(replay(false), "Undo could not restore the asset's original name");
        require(store.assets.at(asset.index).name == previous && !project.has_changes(),
                "Undo did not restore the original name and saved state");
        require(replay(true), "Redo could not restore the new name");
        require(store.assets.at(asset.index).name == "Named" && project.has_changes(),
                "Redo did not restore the new name");
        require_failure([&] { registry.rename(asset, "  "); });
        require(project.registry().find_handle(id) == asset, "Rename changed asset identity");
        project.save();
    }
}

void test_lifecycle_history()
{
    using namespace omega;
    using namespace omega_editor;

    TemporaryDirectory temporary;
    std::vector<ErasedHandle> destroyed;
    destroyed.reserve(2);
    Store<Leaf> store{.destroyed = destroyed};
    AssetSerializationRegistry serializers;
    serializers.register_serializer<Leaf>("test.leaf", store.serializer());
    ProjectAssetSystem project(serializers);
    project.open(temporary.path());
    AssetAuthoringRegistry registry(project, serializers);
    registry.register_type<Leaf>(
        "Leaf",
        {.create = [&](AssetAuthoringContext& context)
         { return context.create<Leaf>("Asset", [&](std::string name) { return store.create(std::move(name)); }); },
         .duplicate =
             [&](AssetAuthoringContext& context, Leaf, std::string name)
         {
             return context.create<Leaf>(std::move(name),
                                         [&](std::string name) { return store.create(std::move(name)); });
         }});

    std::vector<std::pair<std::string, std::function<bool(bool)>>> history;
    registry.set_lifecycle_history(
        [&](std::string label, std::span<const ErasedHandle> handles, bool created)
        {
            ProjectAssetSystem::AssetIds ids;
            for (const auto handle : handles)
                ids.push_back(*project.registry().find_id(handle));
            auto edit = project.membership_edit(std::move(ids), {});
            if (!created)
                edit(false);
            history.emplace_back(std::move(label),
                                 [edit = std::move(edit), created](bool forward) { return edit(forward == created); });
        });

    const auto original = registry.create(typeid(Leaf));
    const auto copy = registry.duplicate(original);
    const auto copy_id = *project.registry().find_id(copy);
    require(history.size() == 2 && history[0].first == "Create Asset" && history[1].first == "Duplicate Asset",
            "Asset authoring did not publish its operations");
    require(history[1].second(false) && project.is_detached(copy) && project.registry().find_id(original),
            "Undoing a duplicate removed or altered the original");
    require(history[1].second(true) && project.registry().find_handle(copy_id) == copy,
            "Redoing a duplicate did not restore its identity");

    registry.erase(copy);
    require(history.size() == 3 && history.back().first == "Delete Asset" && project.is_detached(copy),
            "Explicit deletion was not recorded");
    require(history.back().second(false) && project.registry().find_handle(copy_id) == copy,
            "Undoing deletion did not restore the asset");
    require(history.back().second(true) && project.is_detached(copy), "Redoing deletion did not remove the asset");
    history.clear();
    require(destroyed.size() == 1 && destroyed.front() == copy && !store.assets.contains(copy.index),
            "Discarding deletion history did not retire the detached asset");
    require(project.registry().find_id(original), "Discarding deletion history removed a surviving asset");
}

} // namespace

int main()
{
    try
    {
        test_authoring();
        test_lifecycle_history();
        test_unnamed_asset_rename();
        std::cout << "Asset authoring tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
