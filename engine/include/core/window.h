#pragma once

#include <string>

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

    private:
        GLFWwindow* m_handle = nullptr;
    };
}