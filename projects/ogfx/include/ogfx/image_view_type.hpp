#ifndef OGFX_IMAGE_VIEW_TYPE_HPP
#define OGFX_IMAGE_VIEW_TYPE_HPP

namespace ogfx
{

enum class ImageViewType
{
    Undefined,
    View1D,
    View2D,
    View3D,
    View1DArray,
    View2DArray,
    Cube,
    CubeArray
};

} // namespace ogfx

#endif // OGFX_IMAGE_VIEW_TYPE_HPP
