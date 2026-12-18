#ifndef OMEGA_IMPORTING_IMPORTED_GEOMETRY_HPP
#define OMEGA_IMPORTING_IMPORTED_GEOMETRY_HPP

#include <omega_graphics/mesh/mesh_asset.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace omega::importing
{

struct ImportedGeometry
{
    std::string name;

    MeshAsset mesh;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_IMPORTED_GEOMETRY_HPP
