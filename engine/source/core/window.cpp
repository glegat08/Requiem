#include "core/window.h"

#include <GLFW/glfw3.h>
#include <stdexcept>

namespace Requiem
{
	Window::Window(const WindowDescription& description)
	{
		if (!glfwInit())
			throw std::runtime_error("failed to initialize glfw");

		// no opengl context
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

		m_handle = glfwCreateWindow(description.width, description.height, description.title.c_str(), nullptr, nullptr);

		if (!m_handle)
		{
			glfwTerminate();
			throw std::runtime_error("failed to create window");
		}
	}

	Window::~Window()
	{
		glfwDestroyWindow(m_handle);
		glfwTerminate();
	}

	bool Window::should_close() const
	{
		return glfwWindowShouldClose(m_handle) == GLFW_TRUE;
	}

	void Window::poll_events() const
	{
		glfwPollEvents();
	}

	GLFWwindow* Window::native_handle() const
	{
		return m_handle;
	}

	std::vector<const char*> Window::required_instance_extensions() const
	{
		uint32_t extension_count = 0;
		const char** extensions = glfwGetRequiredInstanceExtensions(&extension_count);

		// no vulkan loader => null
		if (!extensions)
			throw std::runtime_error("vulkan not supported by glfw");

		return { extensions, extensions + extension_count };
	}
}