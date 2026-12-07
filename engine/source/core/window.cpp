#include "core/window.h"

#include "render/vulkan_check.h"

// glfw vulkan functions declared
#define GLFW_INCLUDE_VULKAN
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
		glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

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

	void Window::wait_events() const
	{
		// thread asleep until an event => no cpu burned while minimized
		glfwWaitEvents();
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
			throw std::runtime_error("vulkan not available: no loader or gpu driver found");

		return { extensions, extensions + extension_count };
	}

	VkSurfaceKHR Window::create_surface(VkInstance instance) const
	{
		VkSurfaceKHR surface = VK_NULL_HANDLE;
		check_vulkan(glfwCreateWindowSurface(instance, m_handle, nullptr, &surface), "failed to create window surface");

		return surface;
	}
	VkExtent2D Window::framebuffer_extent() const
	{
		int width = 0;
		int height = 0;
		glfwGetFramebufferSize(m_handle, &width, &height);

		// pixels, not screen coordinates => right size on high dpi screens
		return { static_cast<uint32_t>(width), static_cast<uint32_t>(height) };
	}
}