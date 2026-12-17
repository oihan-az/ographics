#include <omega/asset_serializer/serializers/model_asset_persistence.hpp>
#include <omega/asset_serializer/serializers/model_serializer.hpp>
#include <omega/asset_serializer/asset_dependencies.hpp>
#include <omega/model/model_system.hpp>

namespace omega
{

AssetSerializer<ModelHandle> make_model_asset_persistence(ModelSystem& models)
{
    AssetSerializer<ModelHandle> entry;
    entry.allow_unloaded = true;
    entry.inspect = [&models](ModelHandle handle) -> std::optional<AssetRuntimeState>
    {
        const auto* model = models.get(handle);
        if (!model)
            return std::nullopt;
        return AssetRuntimeState{model->name};
    };
    entry.rename = [&models](ModelHandle handle, std::string name)
    {
        return models.rename(handle, std::move(name));
    };
    // Models remain owned by ModelSystem, as before. No external reference API
    entry.retain = [&models](ModelHandle handle)
    {
        return models.is_valid(handle);
    };
    entry.release = [](ModelHandle) {};
    entry.dependencies = [](const nlohmann::json& data)
    {
        std::vector<PersistentAssetId> dependencies;
        for (const auto& reference : data.at("references"))
            append_asset_dependency(dependencies, reference);
        for (const auto& mesh : data.at("meshes"))
            for (const auto& primitive : mesh.at("primitives"))
            {
                append_asset_dependency(dependencies, primitive.at("mesh"));
                append_asset_dependency(dependencies, primitive.at("material"));
            }
        return dependencies;
    };
    entry.capture =
        [&models](ModelHandle handle, const ProjectAssetDesc*, bool, const AssetSerializationContext& context)
    {
        const auto* model = models.get(handle);
        if (!model)
            throw std::invalid_argument("Cannot persist an invalid model");
        return serialize_model(*model, context.write_asset);
    };
    entry.restore = [&models](const ProjectAssetDesc& desc, const ProjectAssetRegistry& registry)
    {
        auto model = deserialize_model(desc.data, registry);
        model.name = desc.name;
        return models.register_model(std::move(model));
    };
    entry.finalize = [](ModelHandle, const ProjectAssetDesc&) {};
    entry.reset = [](ModelHandle) {};
    entry.destroy = [&models](ModelHandle handle)
    {
        models.unload(handle);
    };
    return entry;
}

} // namespace omega
