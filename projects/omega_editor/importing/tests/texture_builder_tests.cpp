#include <omega_importing/texture/texture_builder.hpp>
#include <omega_importing/texture/texture_color_space.hpp>

#include <iostream>
#include <stdexcept>

int main()
{
    using namespace omega;
    using namespace omega::importing;

    try
    {
        const std::vector<std::byte> data(16, std::byte{127});
        auto texture = make_texture_2d(2, 2, ogfx::Format::RGBA8_UNORM, data);
        if (texture.width != 2 || texture.height != 2 || texture.mip_levels != 2 || texture.subresources.size() != 1 ||
            texture.subresources.front().data != data)
            throw std::runtime_error("Invalid texture construction");

        set_texture_color_space(texture, TextureColorSpace::SRGB);
        if (texture.format != ogfx::Format::RGBA8_SRGB || texture.subresources.front().data != data)
            throw std::runtime_error("Incorrect color space selection");

        set_texture_color_space(texture, TextureColorSpace::Linear);
        if (texture.format != ogfx::Format::RGBA8_UNORM)
            throw std::runtime_error("Incorrect linear sampling format");

        bool rejected = false;
        try
        {
            make_texture_2d(2, 2, ogfx::Format::RGBA8_UNORM, std::vector<std::byte>(12));
        }
        catch (const std::invalid_argument&)
        {
            rejected = true;
        }

        if (!rejected)
            throw std::runtime_error("Incorrectly sized texture data was accepted");

        std::cout << "Texture builder tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
