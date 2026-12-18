#ifndef OMEGA_EDITOR_HIGHLIGHT_DRAW_LIST_HPP
#define OMEGA_EDITOR_HIGHLIGHT_DRAW_LIST_HPP

#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>

#include <cstdint>
#include <vector>

namespace omega_editor
{

struct HighlightVertex
{
    omega::Vector3 position;
    omega::Vector4 color;
};

struct MeshHighlight
{
    omega::MeshHandle mesh;
    omega::Matrix4 model{1.0f};
    omega::Vector4 color{1.0f};
};

class HighlightDrawList
{
  public:
    void clear();

    bool empty() const;

    void line(const omega::Vector3& start, const omega::Vector3& end, const omega::Vector4& color);

    void circle(const omega::Vector3& center, const omega::Vector3& axis_x, const omega::Vector3& axis_y, float radius,
                const omega::Vector4& color, uint32_t segments = 48);

    void sphere(const omega::Vector3& center, float radius, const omega::Vector4& color, uint32_t segments = 48);

    void view_sphere(const omega::Vector3& center, float radius, const omega::Vector3& view_position,
                     const omega::Vector3& view_forward, bool perspective, const omega::Vector4& color,
                     uint32_t segments = 96);

    void spherical_cone(const omega::Vector3& origin, const omega::Vector3& direction, float range, float half_angle,
                        const omega::Vector4& color, bool draw_cap = true, uint32_t segments = 48);

    void view_spherical_cone(const omega::Vector3& origin, const omega::Vector3& direction, float range,
                             float half_angle, const omega::Vector3& view_position, const omega::Vector3& view_forward,
                             bool perspective, const omega::Vector4& color, bool draw_cap = true,
                             uint32_t segments = 96);

    void arrow(const omega::Vector3& start, const omega::Vector3& end, float head_length, const omega::Vector4& color);

    void frustum(const omega::Matrix4& world_from_clip, const omega::Vector4& color);

    void mesh_outline(omega::MeshHandle mesh, const omega::Matrix4& model, const omega::Vector4& color);

    const std::vector<HighlightVertex>& line_vertices() const;
    const std::vector<MeshHighlight>& mesh_highlights() const;

  private:
    std::vector<HighlightVertex> m_line_vertices;
    std::vector<MeshHighlight> m_mesh_highlights;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_HIGHLIGHT_DRAW_LIST_HPP
