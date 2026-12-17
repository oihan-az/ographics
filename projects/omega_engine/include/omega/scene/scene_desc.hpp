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
};

struct SceneEntityDesc
{
    std::string id;
    std::optional<std::string> parent;
    std::map<std::string, SerializedComponent> components;
};

struct SceneDesc
{
    std::vector<SceneEntityDesc> entities;
};

} // namespace omega

#endif // OMEGA_SCENE_DESC_HPP
