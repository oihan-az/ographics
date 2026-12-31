#ifndef OMEGA_EDITOR_FFMPEG_TOOL_HPP
#define OMEGA_EDITOR_FFMPEG_TOOL_HPP

#include <filesystem>
#include <future>
#include <set>
#include <stop_token>
#include <string>

namespace omega_editor
{

struct FfmpegBuild
{
    std::filesystem::path executable;
    std::set<std::string> encoders;
};

class FfmpegTool
{
  public:
    ~FfmpegTool();

    void update();
    void install();
    void locate(std::filesystem::path executable);
    void cancel();

    const std::filesystem::path& executable() const { return m_build.executable; }
    bool supports(const char* encoder) const { return m_build.encoders.contains(encoder); }
    const std::string& status() const { return m_status; }
    bool busy() const { return m_job.valid(); }

  private:
    std::future<FfmpegBuild> m_job;
    std::stop_source m_stop;
    FfmpegBuild m_build;
    std::string m_status;
    bool m_checked = false;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_FFMPEG_TOOL_HPP
