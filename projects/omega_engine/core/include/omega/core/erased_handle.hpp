#ifndef OMEGA_ERASED_HANDLE_HPP
#define OMEGA_ERASED_HANDLE_HPP

#include <cstdint>
#include <cstddef>
#include <functional>
#include <typeindex>

namespace omega
{

struct ErasedHandle
{
    std::type_index type = typeid(void);
    uint32_t index = 0;
    uint32_t generation = 0;
    bool operator==(const ErasedHandle&) const = default;

    template <typename THandle> static ErasedHandle from(THandle handle)
    {
        return {typeid(THandle), handle.index, handle.generation};
    }
};

struct ErasedHandleHash
{
    size_t operator()(const ErasedHandle& id) const noexcept
    {
        return id.type.hash_code() ^ std::hash<uint64_t>{}((uint64_t(id.generation) << 32) | id.index);
    }
};

} // namespace omega

#endif // OMEGA_ERASED_HANDLE_HPP
