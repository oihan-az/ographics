#ifndef OMEGA_IMPORTING_MODEL_NODE_HPP
#define OMEGA_IMPORTING_MODEL_NODE_HPP

#include <omega_scene/transform/transform.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace omega::importing
{

struct ModelNode
{
    std::string name;

    Transform local_transform;

    std::vector<uint32_t> meshes;

    std::vector<uint32_t> children;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_MODEL_NODE_HPP
