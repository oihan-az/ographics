#include <omega_serialization/asset/asset_serialization_registry.hpp>

#include <stdexcept>

namespace omega
{

void AssetSerializationRegistry::add(AssetSerializationEntry entry)
{
    if (m_entries.contains(entry.key) || m_types.contains(entry.handle_type))
        throw std::invalid_argument("Duplicate asset serialization registration: " + entry.key);
    const auto key = entry.key;
    const auto type = entry.handle_type;
    m_entries.emplace(key, std::move(entry));
    try
    {
        m_types.emplace(type, key);
    }
    catch (...)
    {
        m_entries.erase(key);
        throw;
    }
}

const AssetSerializationEntry& AssetSerializationRegistry::require(std::type_index type) const
{
    const auto it = m_types.find(type);
    if (it == m_types.end())
        throw std::invalid_argument("Unsupported runtime asset type");
    return m_entries.at(it->second);
}

const AssetSerializationEntry& AssetSerializationRegistry::require(std::string_view key) const
{
    const auto it = m_entries.find(key);
    if (it == m_entries.end())
        throw std::invalid_argument("Unknown persistent asset type: " + std::string(key));
    return it->second;
}

} // namespace omega
