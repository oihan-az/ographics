#include <omega_editor/recording/ffmpeg_tool.hpp>
#include <omega_editor/recording/video_encoder.hpp>

#include <omega_editor/settings/editor_storage_paths.hpp>
#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>

#include <chrono>
#include <memory>
#include <string_view>
#include <sstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)
#include <windows.h>
#include <wincrypt.h>
#endif // _WIN32

namespace omega_editor
{
namespace
{

#ifdef _WIN32

constexpr wchar_t release_url[] =
    L"https://github.com/GyanD/codexffmpeg/releases/download/9.1/ffmpeg-9.1-essentials_build.zip";
constexpr wchar_t archive_hash[] = L"B9BBBB3ACECE000CBEEC994F856649354E52C773807841E78908374B24D658FD";
constexpr wchar_t release_directory[] = L"ffmpeg-9.1-essentials_build";

struct CloseHandleDeleter
{
    void operator()(void* value) const
    {
        if (value && value != INVALID_HANDLE_VALUE)
            CloseHandle(value);
    }
};
using Handle = std::unique_ptr<void, CloseHandleDeleter>;

void check_stop(std::stop_token stop)
{
    if (stop.stop_requested())
        throw std::runtime_error("FFmpeg setup canceled");
}

std::filesystem::path tools_directory()
{
    return default_editor_storage_paths().directory / "Tools" / "FFmpeg";
}

std::filesystem::path managed_executable(const std::filesystem::path& root)
{
    return root / release_directory / "bin" / "ffmpeg.exe";
}

std::filesystem::path path_executable()
{
    const auto count = GetEnvironmentVariableW(L"PATH", nullptr, 0);
    if (!count)
        return {};

    std::wstring search(count, L'\0');
    const auto length = GetEnvironmentVariableW(L"PATH", search.data(), count);
    if (!length || length >= count)
        return {};

    std::wstring result(32768, L'\0');
    const auto found =
        SearchPathW(search.c_str(), L"ffmpeg.exe", nullptr, static_cast<DWORD>(result.size()), result.data(), nullptr);
    if (!found || found >= result.size())
        return {};
    result.resize(found);
    return std::filesystem::absolute(result);
}

void run_process(const std::filesystem::path& executable, std::wstring args, const std::filesystem::path& log,
                 std::stop_token stop, std::chrono::seconds timeout)
{
    check_stop(stop);
    SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    Handle sink(CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                            nullptr));
    const Handle input(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING,
                                   FILE_ATTRIBUTE_NORMAL, nullptr));
    if (sink.get() == INVALID_HANDLE_VALUE || input.get() == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Could not open the FFmpeg setup log or input");

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = input.get();
    startup.hStdOutput = sink.get();
    startup.hStdError = sink.get();

    std::wstring command = L"\"" + executable.native() + L"\" " + std::move(args);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr,
                        &startup, &process))
        throw std::runtime_error("Could not start " + omega::path_to_utf8(executable.filename()) + " (Windows error " +
                                 std::to_string(GetLastError()) + ")");

    const Handle child(process.hProcess);
    const Handle child_thread(process.hThread);
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    for (;;)
    {
        const auto wait = WaitForSingleObject(child.get(), 100);
        if (wait == WAIT_OBJECT_0)
            break;

        if (stop.stop_requested() || wait != WAIT_TIMEOUT || std::chrono::steady_clock::now() >= deadline)
        {
            TerminateProcess(child.get(), 1);
            WaitForSingleObject(child.get(), INFINITE);
            check_stop(stop);
            throw std::runtime_error("Timed out waiting for " + omega::path_to_utf8(executable.filename()));
        }
    }

    sink.reset();
    DWORD exit_code = 1;
    if (!GetExitCodeProcess(child.get(), &exit_code) || exit_code != 0)
    {
        std::string details;
        try
        {
            details = omega::read_text_file(log, 128 * 1024);
            if (details.size() > 2048)
                details.resize(2048);
        }
        catch (const std::exception&)
        {
        }
        throw std::runtime_error(omega::path_to_utf8(executable.filename()) + " failed" +
                                 (details.empty() ? "" : ". " + details));
    }
}

FfmpegBuild verify_encoder(const std::filesystem::path& executable, std::stop_token stop)
{
    if (!executable.is_absolute() || !std::filesystem::is_regular_file(executable))
        throw std::runtime_error("Choose the full path to an FFmpeg executable");

    const omega::TemporaryDirectory temporary;
    const auto log = temporary.path() / "ffmpeg.txt";
    run_process(executable, L"-hide_banner -encoders", log, stop, std::chrono::seconds(15));

    FfmpegBuild build{executable, {}};
    std::istringstream encoders(omega::read_text_file(log, 128 * 1024));
    for (std::string line; std::getline(encoders, line);)
    {
        std::istringstream entry(line);
        std::string flags;
        std::string codec;
        if (entry >> flags >> codec && flags.starts_with('V'))
            build.encoders.insert(codec);
    }
    for (const auto& format : video_formats)
        if (build.encoders.contains(format.encoder))
            return build;
    for (const auto& format : image_formats)
        if (build.encoders.contains(format.encoder))
            return build;
    throw std::runtime_error("No supported capture encoders found in this FFmpeg build");
}

FfmpegBuild detect_encoder(std::stop_token stop)
{
    const auto root = tools_directory();
    const auto saved = root / "Executable.txt";
    std::filesystem::path located;
    std::string last_error = "FFmpeg is required for capture";
    try
    {
        if (std::filesystem::exists(saved))
            located = omega::path_from_utf8(omega::read_text_file(saved, 64 * 1024));
    }
    catch (const std::exception& error)
    {
        last_error = error.what();
    }

    for (const auto& candidate : {located, managed_executable(root), path_executable()})
    {
        if (candidate.empty() || !std::filesystem::is_regular_file(candidate))
            continue;
        try
        {
            return verify_encoder(candidate, stop);
        }
        catch (const std::exception& error)
        {
            check_stop(stop);
            last_error = error.what();
        }
    }
    throw std::runtime_error(last_error);
}

std::wstring literal(std::wstring_view value)
{
    std::wstring result = L"'";
    for (const wchar_t ch : value)
    {
        result += ch;
        if (ch == L'\'')
            result += ch;
    }
    result += L"'";
    return result;
}

std::wstring encode_command(const std::wstring& script)
{
    const auto* bytes = reinterpret_cast<const BYTE*>(script.data());
    const auto size = static_cast<DWORD>(script.size() * sizeof(wchar_t));
    constexpr DWORD flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    DWORD length = 0;
    if (!CryptBinaryToStringW(bytes, size, flags, nullptr, &length))
        throw std::runtime_error("Could not encode the FFmpeg setup command");
    std::wstring encoded(length, L'\0');
    if (!CryptBinaryToStringW(bytes, size, flags, encoded.data(), &length))
        throw std::runtime_error("Could not encode the FFmpeg setup command");
    return encoded.c_str();
}

FfmpegBuild install_encoder(std::stop_token stop)
{
    const auto root = tools_directory();
    std::filesystem::create_directories(root);
    const auto executable = managed_executable(root);
    if (std::filesystem::exists(executable))
    {
        return verify_encoder(executable, stop);
    }

    const omega::TemporaryDirectory staging(root);
    const auto archive = staging.path() / "ffmpeg.zip";
    const auto unpack = staging.path() / "unpacked";

    wchar_t system_directory[MAX_PATH]{};
    const auto length = GetSystemDirectoryW(system_directory, MAX_PATH);
    if (!length || length >= MAX_PATH)
        throw std::runtime_error("Could not locate Windows PowerShell");
    const auto powershell = std::filesystem::path(system_directory) / "WindowsPowerShell" / "v1.0" / "powershell.exe";

    const std::wstring script = L"$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'; "
                                L"[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; "
                                L"$archive = " +
                                literal(archive.native()) +
                                L"; "
                                L"Invoke-WebRequest -UseBasicParsing -TimeoutSec 300 -Uri " +
                                literal(release_url) +
                                L" -OutFile $archive; "
                                L"if ((Get-FileHash -Algorithm SHA256 -LiteralPath $archive).Hash -ne " +
                                literal(archive_hash) +
                                L") { throw 'FFmpeg archive checksum did not match' }; "
                                L"Expand-Archive -LiteralPath $archive -DestinationPath " +
                                literal(unpack.native());

    run_process(powershell, L"-NoProfile -NonInteractive -EncodedCommand " + encode_command(script),
                staging.path() / "install.txt", stop, std::chrono::minutes(6));

    const auto extracted = unpack / release_directory;
    auto build = verify_encoder(extracted / "bin" / "ffmpeg.exe", stop);
    check_stop(stop);

    const auto destination = root / release_directory;
    if (!MoveFileW(extracted.c_str(), destination.c_str()))
    {
        if (!std::filesystem::is_regular_file(executable))
            throw std::runtime_error("Could not publish the FFmpeg installation");
        return verify_encoder(executable, stop);
    }
    build.executable = executable;
    return build;
}

#endif // _WIN32

} // namespace

FfmpegTool::~FfmpegTool()
{
    cancel();
}

void FfmpegTool::update()
{
#ifdef _WIN32
    if (!m_checked)
    {
        m_checked = true;
        m_status = "Checking for FFmpeg";
        m_job = std::async(std::launch::async, detect_encoder, m_stop.get_token());
    }

    if (m_job.valid() && m_job.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
    {
        try
        {
            m_build = m_job.get();
            m_status.clear();
        }
        catch (const std::exception& error)
        {
            m_status = error.what();
        }
    }
#else
    m_status = "Capture requires Windows and FFmpeg";
#endif // _WIN32
}

void FfmpegTool::install()
{
#ifdef _WIN32
    if (!busy())
    {
        m_checked = true;
        m_stop = std::stop_source{};
        m_status = "Downloading and verifying FFmpeg";
        m_job = std::async(std::launch::async, install_encoder, m_stop.get_token());
    }
#endif // _WIN32
}

void FfmpegTool::locate(std::filesystem::path executable)
{
#ifdef _WIN32
    if (!busy())
    {
        m_checked = true;
        m_stop = std::stop_source{};
        m_status = "Checking the selected FFmpeg executable";
        m_job = std::async(
            std::launch::async,
            [executable = std::move(executable)](std::stop_token stop)
            {
                auto build = verify_encoder(executable, stop);
                check_stop(stop);
                const auto root = tools_directory();
                std::filesystem::create_directories(root);
                omega::AtomicFileWriter writer(root / "Executable.txt");
                writer.stream() << omega::path_to_utf8(executable);
                writer.commit();
                return build;
            },
            m_stop.get_token());
    }
#else
    static_cast<void>(executable);
#endif // _WIN32
}

void FfmpegTool::cancel()
{
    m_stop.request_stop();
}

} // namespace omega_editor
