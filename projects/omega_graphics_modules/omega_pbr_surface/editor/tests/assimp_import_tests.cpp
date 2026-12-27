#include <omega_importing/assimp/assimp_scene_reader.hpp>
#include <omega_pbr_surface_editor/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_opaque_material_editor/assimp/materials/opaque_material_reader.hpp>
#include <omega_importing/assimp/assimp_texture_reader.hpp>
#include <assimp/scene.h>
#include <omega_pbr_surface_editor/model/materials/imported_pbr_opaque_material.hpp>
#include <omega_importing/model/prefab_importer.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>

#include <fstream>
#include <iostream>
#include <stdexcept>

int main()
{
    using namespace omega;
    using namespace omega::importing;

    try
    {
        TemporaryDirectory directory;
        const auto path = directory.path() / "triangle.obj";
        std::ofstream(path) << "o Triangle\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";

        const auto geometry = read_assimp_meshes(path);
        if (geometry.size() != 1 || geometry.front().mesh.vertex_count != 3)
            throw std::runtime_error("Invalid imported geometry");

        auto model = read_assimp_scene(path, read_assimp_pbr_opaque_material);
        if (model.meshes.empty() || model.root_nodes.size() != 1 || model.materials.empty() ||
            model.materials.front().type() != typeid(ImportedPbrOpaqueMaterial))
            throw std::runtime_error("Invalid imported scene");

        auto prepared = PrefabImporter::prepare(std::move(model));
        if (prepared.meshes.empty() || prepared.meshes.front().primitives.empty() ||
            prepared.meshes.front().primitives.front().source().vertex_count != 3)
            throw std::runtime_error("Invalid processed geometry");

        // A single scene-level reader shares identical image/color-space combinations
        const auto image_path = directory.path() / "texture.ppm";
        {
            std::ofstream file(image_path, std::ios::binary);
            file << "P6\n1 1\n255\n";
            const char pixel[] = {char(11), char(22), char(33)};
            file.write(pixel, sizeof(pixel));
        }

        aiScene scene;
        aiMaterial material;
        const aiString image("texture.ppm");
        if (material.AddProperty(&image, AI_MATKEY_TEXTURE(aiTextureType_DIFFUSE, 0)) != AI_SUCCESS)
            throw std::runtime_error("Could not configure test texture");

        std::vector<ImportedTexture> textures;
        AssimpTextureReader reader(scene, directory.path(), textures);
        const auto opaque = read_assimp_opaque_material(material, reader);
        const auto pbr = read_assimp_pbr_opaque_material(material, reader);
        if (opaque.base_color_texture == invalid_imported_index ||
            opaque.base_color_texture != pbr.opaque_material.base_color_texture || textures.size() != 1)
            throw std::runtime_error("Base opaque texture was not shared");

        const auto linear = reader.read(material, aiTextureType_DIFFUSE, TextureColorSpace::Linear);
        if (linear == invalid_imported_index || linear == opaque.base_color_texture || textures.size() != 2 ||
            textures[opaque.base_color_texture].texture.format != ogfx::Format::RGBA8_SRGB ||
            textures[linear].texture.format != ogfx::Format::RGBA8_UNORM)
            throw std::runtime_error("Texture sampling color spaces were not separated");

        std::cout << "Assimp import tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
