#ifndef OMEGA_CORE_UUID_HPP
#define OMEGA_CORE_UUID_HPP

#include <string>
#include <string_view>

namespace omega
{

inline constexpr std::string_view nil_uuid = "00000000-0000-0000-0000-000000000000";

// Generate a random UUID version 4 in canonical lowercase notation
std::string generate_uuid();
bool is_canonical_uuid(std::string_view id);

} // namespace omega

#endif // OMEGA_CORE_UUID_HPP
