#ifndef OMEGA_PROJECT_SERIALIZER_HPP
#define OMEGA_PROJECT_SERIALIZER_HPP

#include <omega/project/project_desc.hpp>

namespace omega
{

class ProjectSerializer
{
  public:
    static ProjectDesc load(const std::filesystem::path& manifest_path);
    static void save(const std::filesystem::path& manifest_path, const ProjectDesc& desc);
};

} // namespace omega

#endif // OMEGA_PROJECT_SERIALIZER_HPP
