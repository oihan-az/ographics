#include <oplatform/file_drop_source.hpp>

#include <oplatform/backends/glfw/glfw_access.hpp>
#include <oplatform/window.hpp>

#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif // !defined(GLFW_INCLUDE_NONE)

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace oplatform
{

struct FileDropSource::Impl
{
    GLFWwindow* window = nullptr;

    GLFWdropfun previous_callback = nullptr;

    FileDropBatch pending;

    static inline std::unordered_map<GLFWwindow*, Impl*> instances;

    static void callback(GLFWwindow* window, int count, const char** paths) noexcept
    {
        const auto it = instances.find(window);

        if (it == instances.end())
            return;

        Impl& source = *it->second;

        try
        {
            if (count > 0 && paths)
            {
                FileDropEvent event;

                glfwGetCursorPos(window, &event.x, &event.y);

                event.paths.reserve(static_cast<size_t>(count));

                for (int i = 0; i < count; ++i)
                {
                    if (paths[i])
                    {
                        event.paths.emplace_back(std::filesystem::u8path(paths[i]));
                    }
                }

                if (!event.paths.empty())
                {
                    source.pending.events.push_back(std::move(event));
                }
            }
        }
        catch (...)
        {
            source.pending.capture_failed = true;
        }

        if (source.previous_callback)
        {
            source.previous_callback(window, count, paths);
        }
    }
};

FileDropSource::FileDropSource(Window& window) : m_impl(std::make_unique<Impl>())
{
    m_impl->window = glfw::GLFWAccess::window_handle(window);

    if (!m_impl->window)
    {
        throw std::invalid_argument("File drop source requires a valid window");
    }

    const auto [it, inserted] = Impl::instances.emplace(m_impl->window, m_impl.get());
    if (!inserted)
    {
        throw std::logic_error("Window already has a file drop source");
    }

    m_impl->previous_callback = glfwSetDropCallback(m_impl->window, &Impl::callback);
}

FileDropSource::~FileDropSource()
{
    glfwSetDropCallback(m_impl->window, m_impl->previous_callback);

    Impl::instances.erase(m_impl->window);
}

FileDropBatch FileDropSource::take_events()
{
    return std::exchange(m_impl->pending, FileDropBatch{});
}

} // namespace oplatform
