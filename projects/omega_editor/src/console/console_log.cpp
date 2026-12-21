#include <omega_editor/console/console_log.hpp>

#include <algorithm>
#include <cctype>
#include <deque>
#include <iostream>
#include <mutex>
#include <streambuf>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>

namespace omega_editor
{

namespace
{

ConsoleSeverity severity_for(std::string_view text, bool from_stderr)
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t'))
        text.remove_prefix(1);

    // A bracketed tag can carry a source name before the severity
    while (!text.empty())
    {
        const bool bracketed = text.front() == '[';
        const auto end = text.find(bracketed ? ']' : ':');
        if (end == std::string_view::npos || end > 24)
            break;

        auto label = bracketed ? text.substr(1, end - 1) : text.substr(0, end);
        if (bracketed)
        {
            const auto last = label.find_last_not_of(" 	");
            if (last == std::string_view::npos)
                label = {};
            else
            {
                label = label.substr(0, last + 1);
                const auto separator = label.find_last_of(" 	");
                if (separator != std::string_view::npos)
                    label.remove_prefix(separator + 1);
            }
        }

        std::string normalized(label);
        std::ranges::transform(normalized, normalized.begin(),
                               [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });

        if (normalized == "ERROR")
            return ConsoleSeverity::Error;
        if (normalized == "WARNING")
            return ConsoleSeverity::Warning;
        if (normalized == "INFO")
            return ConsoleSeverity::Info;
        if (normalized == "DEBUG")
            return ConsoleSeverity::Debug;
        if (!bracketed)
            break;

        text.remove_prefix(end + 1);
        while (!text.empty() && text.front() == ' ')
            text.remove_prefix(1);
    }
    return from_stderr ? ConsoleSeverity::Error : ConsoleSeverity::Message;
}

} // namespace

struct ConsoleLog::Capture
{
    static constexpr std::size_t max_lines = 4096;
    static constexpr std::size_t max_line_size = 4096;

    struct Stream : std::streambuf
    {
        Stream(Capture& capture, bool from_stderr) : capture(capture), from_stderr(from_stderr) {}

        int_type overflow(int_type value) override
        {
            if (!traits_type::eq_int_type(value, traits_type::eof()))
            {
                const char ch = traits_type::to_char_type(value);
                xsputn(&ch, 1);
            }
            return traits_type::not_eof(value);
        }

        std::streamsize xsputn(const char* data, std::streamsize count) override
        {
            if (count <= 0)
                return 0;

            std::lock_guard lock(capture.mutex);
            const auto thread = std::this_thread::get_id();
            auto& line = partial_lines[thread];
            std::string_view remaining(data, static_cast<std::size_t>(count));
            while (!remaining.empty())
            {
                const auto newline = remaining.find('\n');
                line.append(remaining.substr(0, std::min(newline, max_line_size - line.size())));
                if (newline == std::string_view::npos)
                    break;

                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                const auto severity = severity_for(line, from_stderr);
                capture.lines.push_back({std::move(line), severity});
                capture.counts.warnings += severity == ConsoleSeverity::Warning;
                capture.counts.errors += severity == ConsoleSeverity::Error;
                if (capture.lines.size() > max_lines)
                {
                    const auto oldest = capture.lines.front().severity;
                    capture.counts.warnings -= oldest == ConsoleSeverity::Warning;
                    capture.counts.errors -= oldest == ConsoleSeverity::Error;
                    capture.lines.pop_front();
                }
                ++capture.revision;
                line.clear();
                remaining.remove_prefix(newline + 1);
            }
            if (line.empty())
                partial_lines.erase(thread);
            return count;
        }

        Capture& capture;
        bool from_stderr;
        std::unordered_map<std::thread::id, std::string> partial_lines;
    };

    std::mutex mutex;
    std::deque<ConsoleLine> lines;
    ConsoleCounts counts;
    std::size_t revision = 0;
    Stream out{*this, false};
    Stream err{*this, true};
    Stream log{*this, false};
    std::streambuf* original_out = std::cout.rdbuf(&out);
    std::streambuf* original_err = std::cerr.rdbuf(&err);
    std::streambuf* original_log = std::clog.rdbuf(&log);

    ~Capture()
    {
        std::clog.rdbuf(original_log);
        std::cerr.rdbuf(original_err);
        std::cout.rdbuf(original_out);
    }
};

ConsoleLog::ConsoleLog() : m_capture(std::make_unique<Capture>()) {}
ConsoleLog::~ConsoleLog() = default;

void ConsoleLog::clear()
{
    std::lock_guard lock(m_capture->mutex);
    m_capture->lines.clear();
    m_capture->counts = {};
    m_capture->out.partial_lines.clear();
    m_capture->err.partial_lines.clear();
    m_capture->log.partial_lines.clear();
    ++m_capture->revision;
}

ConsoleCounts ConsoleLog::counts() const
{
    std::lock_guard lock(m_capture->mutex);
    return m_capture->counts;
}

bool ConsoleLog::update_snapshot(std::vector<ConsoleLine>& lines, std::size_t& revision) const
{
    std::lock_guard lock(m_capture->mutex);
    if (revision == m_capture->revision)
        return false;

    lines.assign(m_capture->lines.begin(), m_capture->lines.end());
    revision = m_capture->revision;
    return true;
}

} // namespace omega_editor
