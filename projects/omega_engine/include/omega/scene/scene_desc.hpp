#ifndef OMEGA_SCENE_DESC_HPP
#define OMEGA_SCENE_DESC_HPP

#include <nlohmann/json.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace omega
{

struct SerializedComponent
{
    uint32_t version = 1;
    nlohmann::json data = nlohmann::json::object();

    bool operator==(const SerializedComponent&) const = default;
};

struct SceneEntityDesc
{
    std::string id;
    std::optional<std::string> parent;
    std::map<std::string, SerializedComponent> components;

    bool operator==(const SceneEntityDesc&) const = default;
};

struct SceneDesc
{
    std::vector<SceneEntityDesc> entities;

    bool operator==(const SceneDesc&) const = default;
};

} // namespace omega

#endif // OMEGA_SCENE_DESC_HPP
