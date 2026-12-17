#include <oplatform/user_directories.hpp>

#include <stdexcept>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)
#include <windows.h>
#else
#include <cstdlib>
#endif // _WIN32

namespace oplatform
{

namespace
{

#ifdef _WIN32

std::filesystem::path environment_path(const wchar_t* name)
{
    const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);
    if (size == 0)
        return {};

    std::wstring value(size, L'\0');
    const DWORD length = GetEnvironmentVariableW(name, value.data(), size);
    if (length == 0 || length >= size)
        throw std::runtime_error("Could not read user directory environment variable");

    value.resize(length);
    return std::filesystem::path(value);
}

#else

std::filesystem::path environment_path(const char* name)
{
    const char* value = std::getenv(name);
    return value ? std::filesystem::path(value) : std::filesystem::path{};
}

#endif // _WIN32

std::filesystem::path validated_directory(const std::filesystem::path& directory)
{
    if (!directory.is_absolute())
        throw std::runtime_error("User directory is unavailable or not absolute");

    return directory.lexically_normal();
}

} // namespace

std::filesystem::path user_home_directory()
{
#ifdef _WIN32
    return validated_directory(environment_path(L"USERPROFILE"));
#else
    return validated_directory(environment_path("HOME"));
#endif // _WIN32
}

std::filesystem::path local_app_data_directory()
{
#ifdef _WIN32
    return validated_directory(environment_path(L"LOCALAPPDATA"));
#elif defined(__APPLE__)
    return user_home_directory() / "Library" / "Application Support";
#else
    const auto directory = environment_path("XDG_DATA_HOME");
    return directory.is_absolute() ? directory.lexically_normal() : user_home_directory() / ".local" / "share";
#endif // _WIN32
}

std::filesystem::path user_config_directory()
{
#if defined(_WIN32) || defined(__APPLE__)
    return local_app_data_directory();
#else
    const auto directory = environment_path("XDG_CONFIG_HOME");
    return directory.is_absolute() ? directory.lexically_normal() : user_home_directory() / ".config";
#endif // defined(_WIN32) || defined(__APPLE__)
}

} // namespace oplatform
