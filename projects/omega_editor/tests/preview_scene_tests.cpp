#include <omega_editor/rendering/preview_scene.hpp>

#include <omega/core/math/vector4.hpp>
#include <omega_graphics/material/material_handle.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{

struct MaterialA
{
};
struct MaterialB
{
};

void require(bool condition)
{
    if (!condition)
        throw std::runtime_error("Preview scene test failed");
}

void test_normalization()
{
    using namespace omega_editor;
    const omega::MeshBounds bounds{{2.0f, 4.0f, 6.0f}, {6.0f, 8.0f, 10.0f}};
    const auto first = omega::ErasedHandle::from(omega::MaterialHandle<MaterialA>{7, 1});
    const auto second = omega::ErasedHandle::from(omega::MaterialHandle<MaterialB>{7, 1});

    omega::Matrix4 translated{1.0f};
    translated[3][0] = 2.0f;

    PreviewScene scene{{{{1, 1}, first, omega::Matrix4{1.0f}},
                        {{2, 1}, second, translated},
                        {{3, 1}, std::nullopt, omega::Matrix4{1.0f}}}};

    require(normalize_preview_scene(scene, bounds));
    require(scene.items.size() == 3);
    require(scene.items[0].material == first);
    require(scene.items[1].material == second);
    require(!scene.items[2].material);

    const auto center = scene.items[0].model * omega::Vector4{4.0f, 6.0f, 8.0f, 1.0f};
    const auto corner = scene.items[0].model * omega::Vector4{6.0f, 8.0f, 10.0f, 1.0f};
    require(std::hypot(center[0], center[1], center[2]) < 0.00001f);
    require(std::abs(std::hypot(corner[0], corner[1], corner[2]) - 0.95f) < 0.00001f);

    const auto transformed_node = scene.items[1].model * omega::Vector4{2.0f, 6.0f, 8.0f, 1.0f};
    require(std::hypot(transformed_node[0], transformed_node[1], transformed_node[2]) < 0.00001f);
}

void test_invalid_bounds()
{
    using namespace omega_editor;

    const auto identity = omega::Matrix4{1.0f};
    PreviewScene scene{{{{1, 1}, std::nullopt, identity}}};
    require(!normalize_preview_scene(scene, {{0, 0, 0}, {0, 0, 0}}));
    require(!normalize_preview_scene(scene, {{1, 0, 0}, {-1, 1, 1}}));
    require(!normalize_preview_scene(scene, {{0, 0, 0}, {std::numeric_limits<float>::infinity(), 1, 1}}));
    require(scene.items[0].model == identity);

    PreviewScene empty;
    require(!normalize_preview_scene(empty, {{0, 0, 0}, {1, 1, 1}}));
}

} // namespace

int main()
{
    try
    {
        test_normalization();
        test_invalid_bounds();
        std::cout << "Preview scene tests passed\n";
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
