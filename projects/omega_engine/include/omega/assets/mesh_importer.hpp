#ifndef OMEGA_MESH_IMPORTER_HPP
#define OMEGA_MESH_IMPORTER_HPP

#include <omega/mesh/mesh_asset.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace omega
{

struct ImportedGeometry
{
    std::string name;

    MeshAsset mesh;
};

class MeshImporter
{
  public:
    static std::vector<ImportedGeometry> import(const std::filesystem::path& path);
};

} // namespace omega

#endif // OMEGA_MESH_IMPORTER_HPP
