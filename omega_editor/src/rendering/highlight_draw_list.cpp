#include <omega_editor/rendering/highlight_draw_list.hpp>

#include <cmath>
#include <numbers>
#include <algorithm>
#include <array>

namespace omega_editor
{

namespace
{

bool is_finite(const omega::Vector3& value)
{
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

bool make_basis(const omega::Vector3& direction, omega::Vector3& forward, omega::Vector3& right, omega::Vector3& up)
{
    const float length_squared = glm::dot(direction, direction);

    if (!std::isfinite(length_squared) || length_squared <= 1e-12f)
    {
        return false;
    }

    forward = direction / std::sqrt(length_squared);

    const omega::Vector3 reference =
        std::abs(forward.y) < 0.99f ? omega::Vector3(0.0f, 1.0f, 0.0f) : omega::Vector3(1.0f, 0.0f, 0.0f);

    right = omega::normalize(glm::cross(forward, reference));

    up = glm::cross(right, forward);

    return true;
}

} // namespace

void HighlightDrawList::clear()
{
    m_line_vertices.clear();
    m_mesh_highlights.clear();
}

bool HighlightDrawList::empty() const
{
    return m_line_vertices.empty() && m_mesh_highlights.empty();
}

void HighlightDrawList::line(const omega::Vector3& start, const omega::Vector3& end, const omega::Vector4& color)
{
    m_line_vertices.push_back({start, color});
    m_line_vertices.push_back({end, color});
}

void HighlightDrawList::circle(const omega::Vector3& center, const omega::Vector3& axis_x, const omega::Vector3& axis_y,
                               float radius, const omega::Vector4& color, uint32_t segments)
{
    if (!std::isfinite(radius) || radius <= 0.0f || segments < 3)
    {
        return;
    }

    constexpr float tau = 2.0f * std::numbers::pi_v<float>;

    const float step = tau / static_cast<float>(segments);

    const auto point = [&](float angle)
    {
        return center + radius * (axis_x * std::cos(angle) + axis_y * std::sin(angle));
    };

    const omega::Vector3 first = point(0.0f);

    omega::Vector3 previous = first;

    for (uint32_t i = 1; i < segments; ++i)
    {
        const omega::Vector3 current = point(static_cast<float>(i) * step);

        line(previous, current, color);

        previous = current;
    }

    line(previous, first, color);
}

void HighlightDrawList::sphere(const omega::Vector3& center, float radius, const omega::Vector4& color,
                               uint32_t segments)
{
    constexpr omega::Vector3 x{1.0f, 0.0f, 0.0f};
    constexpr omega::Vector3 y{0.0f, 1.0f, 0.0f};
    constexpr omega::Vector3 z{0.0f, 0.0f, 1.0f};

    // XY plane
    circle(center, x, y, radius, color, segments);

    // XZ plane
    circle(center, x, z, radius, color, segments);

    // YZ plane
    circle(center, y, z, radius, color, segments);
}

void HighlightDrawList::view_sphere(const omega::Vector3& center, float radius, const omega::Vector3& view_position,
                                    const omega::Vector3& view_forward, bool perspective, const omega::Vector4& color,
                                    uint32_t segments)
{
    if (!std::isfinite(radius) || radius <= 0.0f || segments < 3)
    {
        return;
    }

    const omega::Vector3 to_camera = view_position - center;

    const float distance_squared = glm::dot(to_camera, to_camera);

    omega::Vector3 normal;
    omega::Vector3 right;
    omega::Vector3 up;

    const omega::Vector3 direction = perspective && distance_squared > 1e-12f ? to_camera : -view_forward;

    if (!make_basis(direction, normal, right, up))
    {
        sphere(center, radius, color, segments);
        return;
    }

    omega::Vector3 silhouette_center = center;

    float silhouette_radius = radius;

    if (perspective)
    {
        const float distance = std::sqrt(distance_squared);

        if (distance > radius)
        {
            const float ratio = radius / distance;
            silhouette_center += normal * (radius * ratio);
            silhouette_radius = radius * std::sqrt(std::max(0.0f, 1.0f - ratio * ratio));
        }
    }

    // Camera-facing silhouette
    circle(silhouette_center, right, up, silhouette_radius, color, segments);

    // Two perpendicular great circles
    circle(center, right, normal, radius, color, segments);

    circle(center, up, normal, radius, color, segments);
}

void HighlightDrawList::spherical_cone(const omega::Vector3& origin, const omega::Vector3& direction, float range,
                                       float half_angle, const omega::Vector4& color, bool draw_cap, uint32_t segments)
{
    constexpr float half_pi = std::numbers::pi_v<float> * 0.5f;

    if (!std::isfinite(range) || !std::isfinite(half_angle) || range <= 0.0f || half_angle <= 0.0f ||
        half_angle >= half_pi || segments < 3)
    {
        return;
    }

    omega::Vector3 forward;
    omega::Vector3 right;
    omega::Vector3 up;

    if (!make_basis(direction, forward, right, up))
        return;

    const float height = range * std::cos(half_angle);

    const float radius = range * std::sin(half_angle);

    const omega::Vector3 center = origin + forward * height;

    // Angular boundary at the radial range limit
    circle(center, right, up, radius, color, segments);

    // Four longitudinal boundaries
    const std::array<omega::Vector3, 4> radial_axes{right, up, -right, -up};

    for (const omega::Vector3& axis : radial_axes)
    {
        const omega::Vector3 boundary = center + axis * radius;

        line(origin, boundary, color);
    }

    if (!draw_cap)
        return;

    // Curved cap representing the radial range limit
    constexpr uint32_t arc_segments = 24;

    for (const omega::Vector3& axis : radial_axes)
    {
        omega::Vector3 previous = origin + forward * range;

        for (uint32_t i = 1; i <= arc_segments; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(arc_segments);

            const float angle = half_angle * t;

            const omega::Vector3 current = origin + range * (forward * std::cos(angle) + axis * std::sin(angle));

            line(previous, current, color);

            previous = current;
        }
    }
}

void HighlightDrawList::view_spherical_cone(const omega::Vector3& origin, const omega::Vector3& direction, float range,
                                            float half_angle, const omega::Vector3& view_position,
                                            const omega::Vector3& view_forward, bool perspective,
                                            const omega::Vector4& color, bool draw_cap, uint32_t segments)
{
    constexpr float half_pi = std::numbers::pi_v<float> * 0.5f;

    constexpr float epsilon = 1e-6f;

    if (!std::isfinite(range) || !std::isfinite(half_angle) || range <= 0.0f || half_angle <= 0.0f ||
        half_angle >= half_pi || segments < 3)
    {
        return;
    }

    omega::Vector3 forward;
    omega::Vector3 right;
    omega::Vector3 up;

    if (!make_basis(direction, forward, right, up))
        return;

    const float cos_angle = std::cos(half_angle);
    const float sin_angle = std::sin(half_angle);

    const float height = range * cos_angle;
    const float radius = range * sin_angle;

    const omega::Vector3 rim_center = origin + forward * height;

    // The angular boundary remains a complete circle
    circle(rim_center, right, up, radius, color, segments);

    // Perspective cameras have a finite viewpoint
    // Orthographic cameras have parallel viewing rays
    const omega::Vector3 to_view = perspective ? view_position - origin : -view_forward;

    const float view_length_squared = glm::dot(to_view, to_view);

    if (!std::isfinite(view_length_squared) || view_length_squared <= 1e-12f)
    {
        return;
    }

    const float view_distance = std::sqrt(view_length_squared);

    const omega::Vector3 view_normal = to_view / view_distance;

    // Decompose the viewing direction relative
    // to the cone axis
    const float axial = glm::dot(view_normal, forward);

    const omega::Vector3 lateral = view_normal - forward * axial;

    const float lateral_length = glm::length(lateral);

    // Compute the two tangent generators
    if (lateral_length > epsilon)
    {
        const float k = (axial * sin_angle) / (lateral_length * cos_angle);

        if (std::abs(k) <= 1.0f)
        {
            const omega::Vector3 radial = lateral / lateral_length;

            const omega::Vector3 tangent = glm::cross(forward, radial);

            const float tangent_weight = std::sqrt(std::max(0.0f, 1.0f - k * k));

            const omega::Vector3 radial_a = radial * k + tangent * tangent_weight;

            const omega::Vector3 radial_b = radial * k - tangent * tangent_weight;

            line(origin, rim_center + radial_a * radius, color);

            if (tangent_weight > epsilon)
            {
                line(origin, rim_center + radial_b * radius, color);
            }
        }
    }

    if (!draw_cap)
        return;

    // Calculate the silhouette circle of the range sphere
    float silhouette_offset = 0.0f;
    float silhouette_radius = range;

    if (perspective)
    {
        // A camera inside the sphere has no external
        // tangent silhouette
        if (view_distance <= range)
            return;

        const float ratio = range / view_distance;

        silhouette_offset = range * ratio;

        silhouette_radius = range * std::sqrt(std::max(0.0f, 1.0f - ratio * ratio));
    }

    if (silhouette_radius <= 0.0f)
        return;

    const omega::Vector3 silhouette_center = origin + view_normal * silhouette_offset;

    // Project the cone axis onto the silhouette plane
    const omega::Vector3 projected_axis = forward - view_normal * axial;

    const float projected_length = glm::length(projected_axis);

    // A point belongs to the spherical cone when:
    //
    // dot(point - origin, forward) >= range * cos_angle
    const float threshold = range * cos_angle;

    const float base = silhouette_offset * axial;

    const float amplitude = silhouette_radius * projected_length;

    // When both axes are parallel, the complete
    // silhouette circle is either inside or outside
    if (projected_length <= epsilon || amplitude <= range * epsilon)
    {
        if (base >= threshold)
        {
            omega::Vector3 normal;
            omega::Vector3 axis_x;
            omega::Vector3 axis_y;

            if (make_basis(view_normal, normal, axis_x, axis_y))
            {
                circle(silhouette_center, axis_x, axis_y, silhouette_radius, color, segments);
            }
        }

        return;
    }

    const float cosine_limit = (threshold - base) / amplitude;

    // The silhouette does not intersect the cone
    if (cosine_limit >= 1.0f)
        return;

    const omega::Vector3 axis_x = projected_axis / projected_length;

    const omega::Vector3 axis_y = glm::cross(view_normal, axis_x);

    // The complete silhouette belongs to the cone
    if (cosine_limit <= -1.0f)
    {
        circle(silhouette_center, axis_x, axis_y, silhouette_radius, color, segments);

        return;
    }

    // Only an angular interval of the sphere silhouette
    // belongs to the spotlight's influence volume
    const float arc_half_angle = std::acos(std::clamp(cosine_limit, -1.0f, 1.0f));

    constexpr float pi = std::numbers::pi_v<float>;

    const uint32_t arc_segments =
        std::max(2u, static_cast<uint32_t>(std::ceil(static_cast<float>(segments) * arc_half_angle / pi)));

    const auto point = [&](float angle)
    {
        return silhouette_center + silhouette_radius * (axis_x * std::cos(angle) + axis_y * std::sin(angle));
    };

    omega::Vector3 previous = point(-arc_half_angle);

    for (uint32_t i = 1; i <= arc_segments; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(arc_segments);

        const float angle = -arc_half_angle + 2.0f * arc_half_angle * t;

        const omega::Vector3 current = point(angle);

        line(previous, current, color);

        previous = current;
    }
}

void HighlightDrawList::arrow(const omega::Vector3& start, const omega::Vector3& end, float head_length,
                              const omega::Vector4& color)
{
    const omega::Vector3 direction = end - start;

    const float length_squared = glm::dot(direction, direction);

    if (!std::isfinite(length_squared) || length_squared <= 1e-12f)
    {
        return;
    }

    const float length = std::sqrt(length_squared);

    omega::Vector3 forward;
    omega::Vector3 right;
    omega::Vector3 up;

    if (!make_basis(direction, forward, right, up))
        return;

    line(start, end, color);

    if (!std::isfinite(head_length) || head_length <= 0.0f)
    {
        return;
    }

    head_length = std::min(head_length, length);

    const float head_radius = head_length * 0.4f;

    const omega::Vector3 head_center = end - forward * head_length;

    line(end, head_center + right * head_radius, color);

    line(end, head_center - right * head_radius, color);

    line(end, head_center + up * head_radius, color);

    line(end, head_center - up * head_radius, color);
}

void HighlightDrawList::frustum(const omega::Matrix4& world_from_clip, const omega::Vector4& color)
{
#if OMEGA_CLIP_DEPTH_ZERO_TO_ONE
    constexpr float near_z = 0.0f;
#else
    constexpr float near_z = -1.0f;
#endif // OMEGA_CLIP_DEPTH_ZERO_TO_ONE

    constexpr float far_z = 1.0f;

    const std::array<omega::Vector4, 8> clip_corners{
        // Near plane
        omega::Vector4(-1.0f, -1.0f, near_z, 1.0f), omega::Vector4(1.0f, -1.0f, near_z, 1.0f),
        omega::Vector4(1.0f, 1.0f, near_z, 1.0f), omega::Vector4(-1.0f, 1.0f, near_z, 1.0f),

        // Far plane
        omega::Vector4(-1.0f, -1.0f, far_z, 1.0f), omega::Vector4(1.0f, -1.0f, far_z, 1.0f),
        omega::Vector4(1.0f, 1.0f, far_z, 1.0f), omega::Vector4(-1.0f, 1.0f, far_z, 1.0f)};

    std::array<omega::Vector3, 8> corners;

    // Unproject every corner before emitting geometry
    for (size_t i = 0; i < clip_corners.size(); ++i)
    {
        const omega::Vector4 homogeneous = world_from_clip * clip_corners[i];

        if (!std::isfinite(homogeneous.w) || homogeneous.w == 0.0f)
        {
            return;
        }

        corners[i] = omega::Vector3(homogeneous) / homogeneous.w;

        if (!is_finite(corners[i]))
            return;
    }

    // Near and far planes
    for (size_t i = 0; i < 4; ++i)
    {
        const size_t next = (i + 1) % 4;

        line(corners[i], corners[next], color);

        line(corners[i + 4], corners[next + 4], color);
    }

    // Connections between both planes
    for (size_t i = 0; i < 4; ++i)
    {
        line(corners[i], corners[i + 4], color);
    }
}

void HighlightDrawList::mesh_outline(omega::MeshHandle mesh, const omega::Matrix4& model, const omega::Vector4& color)
{
    if (!mesh.is_valid())
        return;

    m_mesh_highlights.push_back({.mesh = mesh, .model = model, .color = color});
}

const std::vector<HighlightVertex>& HighlightDrawList::line_vertices() const
{
    return m_line_vertices;
}

const std::vector<MeshHighlight>& HighlightDrawList::mesh_highlights() const
{
    return m_mesh_highlights;
}

} // namespace omega_editor
