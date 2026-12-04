#pragma once

#include <string>
#include <vector>

struct GLFWwindow;

namespace Requiem
{
    struct WindowDescription
    {
        std::string title;
        int width = 0;
        int height = 0;
    };

    class Window
    {
    public:
        explicit Window(const WindowDescription& description);
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        bool should_close() const;
        void poll_events() const;
        GLFWwindow* native_handle() const;
        std::vector<const char*> required_instance_extensions() const;

    private:
        GLFWwindow* m_handle = nullptr;
    };
}