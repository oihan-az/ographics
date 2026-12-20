#ifndef OMEGA_EDITOR_TRANSFORM_EDITOR_HPP
#define OMEGA_EDITOR_TRANSFORM_EDITOR_HPP

namespace omega
{

struct Transform;

} // namespace omega

namespace omega_editor
{

bool edit_transform(omega::Transform& transform, bool* active = nullptr);

} // namespace omega_editor

#endif // OMEGA_EDITOR_TRANSFORM_EDITOR_HPP
