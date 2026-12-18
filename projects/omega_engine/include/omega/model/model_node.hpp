#ifndef OMEGA_MODEL_NODE_HPP
#define OMEGA_MODEL_NODE_HPP

#include <omega/transform/transform.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace omega
{

struct ModelNode
{
    std::string name;

    Transform local_transform;

    std::vector<uint32_t> meshes;

    std::vector<uint32_t> children;
};

} // namespace omega

#endif // OMEGA_MODEL_NODE_HPP
