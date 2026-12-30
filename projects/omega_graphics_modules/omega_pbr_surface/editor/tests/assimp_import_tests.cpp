#include <omega_importing/assimp/assimp_scene_reader.hpp>
#include <omega_pbr_surface_editor/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_opaque_material_editor/assimp/materials/opaque_material_reader.hpp>
#include <omega_importing/assimp/assimp_texture_reader.hpp>
#include <assimp/scene.h>
#include <assimp/GltfMaterial.h>
#include <cmath>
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

        // A skipped overlay must not shift later node references onto the wrong mesh
        const auto layers = directory.path() / "layers.obj";
        std::ofstream(directory.path() / "layers.mtl") << "newmtl overlay\nKd 1 1 1\nnewmtl stone\nKd 1 1 1\n";
        std::ofstream(layers) << "mtllib layers.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\n"
                              << "o Above\nusemtl overlay\nf 1 2 3\no Below\nusemtl stone\nf 1 2 4\n";
        const auto unfiltered = read_assimp_scene(layers, read_assimp_pbr_opaque_material);
        const auto filtered =
            read_assimp_scene(layers, read_assimp_pbr_opaque_material, {.excluded_materials = {"overlay"}});
        if (unfiltered.meshes.size() != 2 || filtered.meshes.size() != 1 ||
            filtered.meshes.front().name != unfiltered.meshes.back().name ||
            filtered.nodes.size() != unfiltered.nodes.size())
            throw std::runtime_error("Unexpected material exclusion");
        size_t references = 0;
        for (const auto& node : filtered.nodes)
            for (const auto mesh : node.meshes)
            {
                if (mesh != 0 || node.name != "Below")
                    throw std::runtime_error("Incorrect mesh index after filtering");
                ++references;
            }
        if (references != 1)
            throw std::runtime_error("Missing mesh after filtering");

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

        aiMaterial blended;
        aiString mode("BLEND");
        const aiColor4D color(0.5f, 0.6f, 0.7f, 0.15f);
        const float strength = 0.4f, scale = 0.75f;
        blended.AddProperty(&color, 1, AI_MATKEY_BASE_COLOR);
        blended.AddProperty(&mode, AI_MATKEY_GLTF_ALPHAMODE);
        blended.AddProperty(&image, AI_MATKEY_TEXTURE(aiTextureType_LIGHTMAP, 0));
        blended.AddProperty(&strength, 1, AI_MATKEY_GLTF_TEXTURE_STRENGTH(aiTextureType_LIGHTMAP, 0));
        blended.AddProperty(&scale, 1, AI_MATKEY_GLTF_TEXTURE_SCALE(aiTextureType_NORMALS, 0));
        const auto solid = read_assimp_pbr_opaque_material(blended, reader);
        if (solid.opaque_material.alpha_mask || solid.opaque_material.base_color_factor.w != 1.0f ||
            solid.occlusion_texture != linear || solid.occlusion_strength != strength || solid.normal_scale != scale)
            throw std::runtime_error("Incorrect opaque fallback or glTF factors");

        mode.Set("MASK");
        blended.AddProperty(&mode, AI_MATKEY_GLTF_ALPHAMODE);
        const auto cutout = read_assimp_opaque_material(blended, reader);
        if (!cutout.alpha_mask || cutout.base_color_factor.w != color.a)
            throw std::runtime_error("Masked glTF alpha was lost");

        aiMaterial legacy;
        legacy.AddProperty(&image, AI_MATKEY_TEXTURE(aiTextureType_SPECULAR, 0));
        AssimpTextureReader packed_reader(scene, directory.path(), textures,
                                          {.specular_packing = SpecularTexturePacking::OcclusionRoughnessMetallic});
        const auto packed = read_assimp_pbr_opaque_material(legacy, packed_reader);
        if (packed.occlusion_texture == invalid_imported_index ||
            packed.occlusion_texture != packed.metallic_roughness_texture)
            throw std::runtime_error("ORM did not share the packed linear texture");

        AssimpTextureReader gb_reader(scene, directory.path(), textures,
                                      {.specular_packing = SpecularTexturePacking::RoughnessMetallicGB});
        const auto gb = read_assimp_pbr_opaque_material(legacy, gb_reader);
        if (gb.metallic_roughness_texture == invalid_imported_index || gb.occlusion_texture != invalid_imported_index)
            throw std::runtime_error("Unused packed red channel was bound as occlusion");

        aiMaterial separate;
        separate.AddProperty(&image, AI_MATKEY_TEXTURE(aiTextureType_SPECULAR, 0));
        separate.AddProperty(&image, AI_MATKEY_TEXTURE(aiTextureType_LIGHTMAP, 0));
        if (read_assimp_pbr_opaque_material(separate, gb_reader).occlusion_texture == invalid_imported_index)
            throw std::runtime_error("Separate occlusion texture was lost");

        const float exponent = 30.0f;
        legacy.AddProperty(&exponent, 1, AI_MATKEY_SHININESS);
        AssimpTextureReader phong_reader(scene, directory.path(), textures, {.workflow = MaterialWorkflow::Phong});
        const auto phong = read_assimp_pbr_opaque_material(legacy, phong_reader);
        if (phong.metallic_factor != 0.0f || std::abs(phong.roughness_factor - 0.5f) > 0.0001f ||
            phong.occlusion_texture != invalid_imported_index)
            throw std::runtime_error("Legacy Phong shininess or specular slot was misinterpreted");

        std::cout << "Assimp import tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
