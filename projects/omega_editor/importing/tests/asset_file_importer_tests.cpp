#include <omega_importing/asset_file_importer.hpp>
#include <omega/project/assets/project_asset_system.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace
{

using namespace omega;
using namespace omega::importing;

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

template <typename T> void require_rejected(T&& callback)
{
    try
    {
        callback();
    }
    catch (const std::exception&)
    {
        return;
    }
    throw std::runtime_error("Expected operation to be rejected");
}

template <int Tag> struct Handle
{
    uint32_t index;
    uint32_t generation;
};

using First = Handle<1>;
using Second = Handle<2>;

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
    std::vector<ErasedHandle>& destroyed;

    T create(std::string name)
    {
        const auto index = next++;
        assets.emplace(index, Asset{std::move(name)});
        return {index, 1};
    }

    void destroy(T handle)
    {
        destroyed.push_back(ErasedHandle::from(handle));
        assets.erase(handle.index);
    }

    AssetSerializer<T> serializer()
    {
        AssetSerializer<T> serializer;
        serializer.inspect = [this](T handle) -> std::optional<AssetRuntimeState>
        {
            const auto it = assets.find(handle.index);
            if (it == assets.end() || handle.generation != 1)
                return std::nullopt;
            return AssetRuntimeState{it->second.name};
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
            return std::vector<PersistentAssetId>{};
        };
        serializer.capture = [](T, const PersistentAssetDesc*, bool, const AssetSerializationContext&)
        {
            return nlohmann::json::object();
        };
        serializer.restore = [this](const PersistentAssetDesc& desc, const PersistentAssetRegistry&)
        {
            return create(desc.name);
        };
        serializer.finalize = [](T, const PersistentAssetDesc&) {};
        serializer.reset = [](T) {};
        serializer.destroy = [this](T handle)
        {
            destroy(handle);
        };
        return serializer;
    }
};

enum class Behavior
{
    Success,
    FailFactory,
    FailAfterCreation,
    ReturnExisting,
    ReturnUntracked,
    ReturnDuplicate,
    ReturnEmpty
};

void test_file_importer()
{
    TemporaryDirectory temporary;
    const auto source = temporary.path() / "asset.CUSTOM";
    std::ofstream(source) << "custom source";
    const auto unsupported = temporary.path() / "asset.bad";
    std::ofstream(unsupported) << "custom source";
    const auto directory = temporary.path() / "Assets";
    std::filesystem::create_directories(directory);

    std::vector<ErasedHandle> destroyed;
    destroyed.reserve(32);
    Store<First> first{.assets = {}, .destroyed = destroyed};
    Store<Second> second{.assets = {}, .destroyed = destroyed};

    AssetSerializationRegistry serializers;
    serializers.register_serializer<First>("test.first", first.serializer());
    serializers.register_serializer<Second>("test.second", second.serializer());
    ProjectAssetSystem project(serializers);
    project.open(directory);

    AssetFileImporter importer(&project);
    std::vector<ErasedHandle> recorded;
    importer.set_import_history([&](std::span<const ErasedHandle> batch)
                                { recorded.assign(batch.begin(), batch.end()); });

    Behavior behavior = Behavior::Success;
    int first_calls = 0;
    First existing{};
    const auto create_first = [&](AssetImportContext& context)
    {
        return context.create<First>([&] { return first.create("First"); },
                                     [&](First created) { first.destroy(created); });
    };

    const AssetFileImport<First> first_import = [&](AssetImportContext& context, const std::filesystem::path&)
    {
        ++first_calls;
        return std::vector{create_first(context)};
    };

    importer.register_importer<First>({".custom", ".first"}, first_import);
    importer.register_importer<Second>(
        {".CUSTOM"},
        [&](AssetImportContext& context, const std::filesystem::path&) -> std::vector<Second>
        {
            const auto helper = create_first(context);

            if (behavior == Behavior::FailFactory)
                return {context.create<Second>([]() -> Second { throw std::runtime_error("Injected factory failure"); },
                                               [&](Second created) { second.destroy(created); })};

            if (behavior == Behavior::ReturnExisting)
            {
                context.create<First>([&] { return existing; }, [&](First created) { first.destroy(created); });
            }

            const auto root = context.create<Second>([&] { return second.create("Second"); },
                                                     [&](Second created) { second.destroy(created); });
            if (behavior == Behavior::FailAfterCreation)
                throw std::runtime_error("Injected import failure");
            if (behavior == Behavior::ReturnUntracked)
                return {Second{root.index + 100, root.generation}};
            if (behavior == Behavior::ReturnDuplicate)
                return {root, root};
            if (behavior == Behavior::ReturnEmpty)
                return {};

            (void)helper;
            return {root};
        });

    // Registration and support checks require neither graphics nor a closed enum
    require(importer.supports(typeid(First), source) && importer.supports(typeid(Second), source),
            "Overlapping case-insensitive extensions were not supported");
    require(importer.supported_extensions(typeid(Second)).front() == ".custom", "Extension was not normalized");
    require(!importer.supports(typeid(void), source), "An unregistered type was supported");
    int alternate_calls = 0;
    importer.register_importer<First>({".another"},
                                      [&](AssetImportContext& context, const std::filesystem::path&)
                                      {
                                          ++alternate_calls;
                                          return std::vector{create_first(context)};
                                      });
    require(importer.supported_extensions(typeid(First)).size() == 3, "Disjoint adapters were not registered");
    require_rejected([&] { importer.register_importer<First>({".new", ".CUSTOM"}, first_import); });
    require(!importer.supports(typeid(First), "asset.new"), "Conflicting registration was partially applied");
    importer.register_importer<First>({".multi"},
                                      [&](AssetImportContext& context, const std::filesystem::path&)
                                      {
                                          const auto one = create_first(context);
                                          const auto two = create_first(context);
                                          return std::vector{one, two};
                                      });
    const AssetFileImport<Handle<3>> other_import = [](AssetImportContext&, const std::filesystem::path&)
    {
        return std::vector<Handle<3>>{};
    };
    require_rejected([&] { importer.register_importer<Handle<3>>({"custom"}, other_import); });
    require_rejected([&] { importer.register_importer<Handle<3>>({".custom", ".CUSTOM"}, other_import); });
    require_rejected([&] { importer.register_importer<Handle<3>>({".custom"}, {}); });
    require_rejected([&] { importer.import(typeid(void), source); });
    require_rejected([&] { importer.import(typeid(First), unsupported); });
    require_rejected([&] { importer.import(typeid(First), temporary.path() / "missing.custom"); });
    require_rejected([&] { importer.import(typeid(First), directory); });
    require(first_calls == 0 && alternate_calls == 0, "Invalid source reached import adapter");

    const auto imported = importer.import(typeid(First), source);
    existing = {imported.front().index, imported.front().generation};
    require(imported.size() == 1 && imported.front().type == typeid(First) && first_calls == 1,
            "Import did not dispatch to the requested asset type");
    require(project.registry().find_id(imported.front()) != nullptr && !project.has_changes(),
            "Successful import was not persisted immediately");

    const auto model = importer.import(typeid(Second), source);
    require(model.size() == 1 && model.front().type == typeid(Second) && first_calls == 1,
            "Shared extension dispatched to the wrong importer");
    require(recorded.size() == 2 && std::find(recorded.begin(), recorded.end(), model.front()) != recorded.end() &&
                std::find(recorded.begin(), recorded.end(), imported.front()) == recorded.end(),
            "Import history omitted an auxiliary asset or included an existing asset");
    require(project.registry().entries().size() == 3 && !project.has_changes(),
            "The complete batch, including auxiliary assets, was not persisted");

    const auto alternate_source = temporary.path() / "asset.ANOTHER";
    std::ofstream(alternate_source) << "another source";
    const auto alternate = importer.import(typeid(First), alternate_source);
    require(alternate.size() == 1 && alternate_calls == 1 && first_calls == 1,
            "Disjoint extension dispatched to the wrong adapter");

    const auto multi_source = temporary.path() / "asset.multi";
    std::ofstream(multi_source) << "multiple roots";
    const auto multi = importer.import(typeid(First), multi_source);
    require(multi.size() == 2 && multi.front() != multi.back() && project.registry().find_id(multi.front()) &&
                project.registry().find_id(multi.back()) && !project.has_changes(),
            "A multi-root file import did not persist every returned asset");

    const auto before_first = first.assets.size();
    const auto before_second = second.assets.size();
    const auto before_project = project.registry().entries().size();

    const auto check_failed_import = [&](Behavior failure, size_t count)
    {
        const auto start = destroyed.size();
        behavior = failure;
        require_rejected([&] { importer.import(typeid(Second), source); });
        behavior = Behavior::Success;
        require(first.assets.size() == before_first && second.assets.size() == before_second,
                "Failed import leaked runtime assets");
        require(project.registry().entries().size() == before_project && !project.has_changes(),
                "Failed import changed the project");
        require(destroyed.size() == start + count, "Failed import did not roll back its complete batch");
        require(destroyed.back().type == typeid(First), "Import cleanup was not performed in reverse order");
        if (count == 2)
            require(destroyed[start].type == typeid(Second), "Dependent asset was not destroyed first");
    };

    check_failed_import(Behavior::FailFactory, 1);
    check_failed_import(Behavior::FailAfterCreation, 2);
    check_failed_import(Behavior::ReturnExisting, 1);
    check_failed_import(Behavior::ReturnUntracked, 2);
    check_failed_import(Behavior::ReturnDuplicate, 2);
    check_failed_import(Behavior::ReturnEmpty, 2);
    require(first.assets.contains(existing.index), "An existing project asset was destroyed");

    second.fail_retain = true;
    check_failed_import(Behavior::Success, 2);
    second.fail_retain = false;
    for (const auto& [index, asset] : first.assets)
        require(asset.references == 1, "Project retain was not rolled back");

    PersistentAssetRegistry durable;
    durable.load(directory);
    require(durable.entries().size() == before_project, "A failed import changed the durable registry");

    bool did_prepare = false;
    bool did_finalize = false;
    importer.register_prepared_importer<First>(
        {".prepared"},
        [&](const std::filesystem::path&)
        {
            did_prepare = true;
            return std::string("Prepared");
        },
        [&](AssetImportContext& context, std::string name)
        {
            did_finalize = true;
            return std::vector{context.create<First>([&] { return first.create(std::move(name)); },
                                                     [&](First handle) { first.destroy(handle); })};
        });
    const auto prepared_source = temporary.path() / "asset.prepared";
    std::ofstream(prepared_source) << "data";
    auto prepared = importer.prepare(typeid(First), prepared_source);
    require(did_prepare && !did_finalize, "Preparation performed runtime registration");
    const auto result = importer.commit(std::move(prepared), "template:prepared");
    require(did_finalize && result.size() == 1, "Prepared import did not finalize");
    require(recorded == result, "Prepared import did not report its committed asset batch");
    const auto* entry = project.registry().find_source("template:prepared");
    require(entry && entry->id == *project.registry().find_id(result.front()), "Source key was not persisted");

    // The original non-project import mode remains available
    AssetFileImporter transient;
    transient.register_importer<First>({".custom"}, first_import);
    const auto runtime = transient.import(typeid(First), source);
    require(first.assets.contains(runtime.front().index) && !project.registry().find_id(runtime.front()),
            "Transient import unexpectedly persisted an asset");
}

} // namespace

int main()
{
    try
    {
        test_file_importer();
        std::cout << "Asset file importer tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
