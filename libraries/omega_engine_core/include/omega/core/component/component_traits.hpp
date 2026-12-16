#ifndef OMEGA_COMPONENT_TRAITS_HPP
#define OMEGA_COMPONENT_TRAITS_HPP

#include <type_traits>

namespace omega
{

template <typename... T> struct TypeList
{
};

template <typename T> struct ComponentTraits
{
    using Dependencies = TypeList<>;
};

template <typename T> struct ComponentBases
{
    using Types = TypeList<>;
};

template <typename T> struct AnyDerived
{
    using Base = T;
};

template <typename T> struct IsAnyDerived : std::false_type
{
};

template <typename T> struct IsAnyDerived<AnyDerived<T>> : std::true_type
{
    using Base = T;
};

} // namespace omega

#endif // OMEGA_COMPONENT_TRAITS_HPP
