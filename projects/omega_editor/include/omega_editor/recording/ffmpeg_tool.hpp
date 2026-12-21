#ifndef OMEGA_EDITOR_FFMPEG_TOOL_HPP
#define OMEGA_EDITOR_FFMPEG_TOOL_HPP

#include <filesystem>
#include <future>
#include <stop_token>
#include <string>

namespace omega_editor
{

class FfmpegTool
{
  public:
    ~FfmpegTool();

    void update();
    void install();
    void locate(std::filesystem::path executable);
    void cancel();

    const std::filesystem::path& executable() const { return m_executable; }
    const std::string& status() const { return m_status; }
    bool busy() const { return m_job.valid(); }

  private:
    std::future<std::filesystem::path> m_job;
    std::stop_source m_stop;
    std::filesystem::path m_executable;
    std::string m_status;
    bool m_checked = false;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_FFMPEG_TOOL_HPP
