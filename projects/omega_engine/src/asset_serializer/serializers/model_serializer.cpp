#include <omega/asset_serializer/serializers/model_serializer.hpp>
#include <omega/component_serializer/serializers/transform_serializer.hpp>
#include <omega/model/loaded_model.hpp>
#include <omega/model/model_handle.hpp>
#include <omega/serialization/json_value.hpp>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

namespace omega
{

namespace
{

std::vector<uint32_t> read_indices(const nlohmann::json& data)
{
    if (!data.is_array())
        throw std::invalid_argument("Expected a model index array");
    std::vector<uint32_t> result;
    result.reserve(data.size());
    for (const auto& value : data)
        result.push_back(json_uint32(value));
    return result;
}

void validate_model(const LoadedModel& model)
{
    if (model.nodes.empty() || model.root_nodes.size() != 1 || model.root_nodes.front() >= model.nodes.size())
        throw std::invalid_argument("Invalid model root");

    for (const auto& node : model.nodes)
    {
        for (const auto mesh : node.meshes)
            if (mesh >= model.meshes.size())
                throw std::invalid_argument("Invalid model mesh reference");
        for (const auto child : node.children)
            if (child >= model.nodes.size())
                throw std::invalid_argument("Invalid model child reference");
    }

    std::vector<uint32_t> pending = model.root_nodes;
    std::unordered_set<uint32_t> visited;
    while (!pending.empty())
    {
        const auto node = pending.back();
        pending.pop_back();
        if (!visited.insert(node).second)
            throw std::invalid_argument("Model hierarchy contains a cycle or multiple parents");

        const auto& children = model.nodes[node].children;
        pending.insert(pending.end(), children.begin(), children.end());
    }
    if (visited.size() != model.nodes.size())
        throw std::invalid_argument("Unreachable model node");
}

} // namespace

nlohmann::json serialize_model(const LoadedModel& model, const AssetReferenceWriter& write)
{
    using Json = nlohmann::json;
    validate_model(model);

    Json meshes = Json::array();
    for (const auto& mesh : model.meshes)
    {
        Json primitives = Json::array();
        for (const auto& primitive : mesh.primitives)
        {
            primitives.push_back({
                {"mesh", serialize_asset_reference(primitive.mesh, write)},
                {"material", write(primitive.material)},
            });
        }
        meshes.push_back({{"name", mesh.name}, {"primitives", std::move(primitives)}});
    }
    Json nodes = Json::array();
    for (const auto& node : model.nodes)
    {
        nodes.push_back({
            {"name", node.name},
            {"transform", serialize_transform(node.local_transform)},
            {"meshes", node.meshes},
            {"children", node.children},
        });
    }
    // Preserve imported assets not referenced by any primitive as well
    Json references = Json::array();
    for (const auto& reference : model.references)
        references.push_back(write(reference));

    std::sort(references.begin(), references.end());

    return {{"meshes", std::move(meshes)},
            {"nodes", std::move(nodes)},
            {"root_nodes", model.root_nodes},
            {"references", std::move(references)}};
}

LoadedModel deserialize_model(const nlohmann::json& data, const ProjectAssetRegistry& registry)
{
    LoadedModel model;
    const auto& meshes = data.at("meshes");
    const auto& nodes = data.at("nodes");
    const auto& references = data.at("references");
    if (!meshes.is_array() || !nodes.is_array() || !references.is_array())
        throw std::invalid_argument("Invalid model arrays");

    std::unordered_set<AssetId, AssetIdHash> dependencies;
    for (const auto& mesh : meshes)
    {
        LoadedMesh loaded;
        loaded.name = mesh.at("name").get<std::string>();
        const auto& primitives = mesh.at("primitives");
        if (!primitives.is_array())
            throw std::invalid_argument("Invalid model primitives");

        for (const auto& primitive : primitives)
        {
            const auto geometry = deserialize_asset_reference<MeshHandle>(primitive.at("mesh"), registry);
            const auto material = registry.find_handle(primitive.at("material").get<PersistentAssetId>());
            if (!geometry.is_valid() || !material || material->type == typeid(void) ||
                material->type == typeid(ModelHandle))
                throw std::invalid_argument("Missing model primitive asset");

            loaded.primitives.push_back({geometry, *material});
            dependencies.insert(AssetId::from(geometry));
            dependencies.insert(*material);
        }
        model.meshes.push_back(std::move(loaded));
    }
    for (const auto& node : nodes)
    {
        model.nodes.push_back({
            .name = node.at("name").get<std::string>(),
            .local_transform = deserialize_transform(node.at("transform")),
            .meshes = read_indices(node.at("meshes")),
            .children = read_indices(node.at("children")),
        });
    }
    model.root_nodes = read_indices(data.at("root_nodes"));

    for (const auto& reference : references)
    {
        const auto handle = registry.find_handle(reference.get<PersistentAssetId>());
        if (!handle || handle->type == typeid(ModelHandle))
            throw std::invalid_argument("Invalid model asset dependency");
        dependencies.insert(*handle);
    }
    model.references.assign(dependencies.begin(), dependencies.end());
    validate_model(model);
    return model;
}

} // namespace omega
