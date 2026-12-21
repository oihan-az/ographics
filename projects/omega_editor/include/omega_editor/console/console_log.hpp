#ifndef OMEGA_EDITOR_CONSOLE_LOG_HPP
#define OMEGA_EDITOR_CONSOLE_LOG_HPP

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace omega_editor
{

enum class ConsoleSeverity
{
    Message,
    Debug,
    Info,
    Warning,
    Error
};

struct ConsoleLine
{
    std::string text;
    ConsoleSeverity severity = ConsoleSeverity::Message;
};

struct ConsoleCounts
{
    std::size_t warnings = 0;
    std::size_t errors = 0;
};

class ConsoleLog
{
  public:
    ConsoleLog();
    ~ConsoleLog();
    ConsoleLog(const ConsoleLog&) = delete;
    ConsoleLog& operator=(const ConsoleLog&) = delete;

    void clear();
    ConsoleCounts counts() const;
    bool update_snapshot(std::vector<ConsoleLine>& lines, std::size_t& revision) const;

  private:
    struct Capture;
    std::unique_ptr<Capture> m_capture;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_CONSOLE_LOG_HPP
