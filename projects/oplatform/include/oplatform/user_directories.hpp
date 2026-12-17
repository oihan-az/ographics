#ifndef OPLATFORM_USER_DIRECTORIES_HPP
#define OPLATFORM_USER_DIRECTORIES_HPP

#include <filesystem>

namespace oplatform
{

std::filesystem::path user_home_directory();
std::filesystem::path local_app_data_directory();
std::filesystem::path user_config_directory();

} // namespace oplatform

#endif // OPLATFORM_USER_DIRECTORIES_HPP
