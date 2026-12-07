#pragma once

#include <vulkan/vulkan.h>

namespace Requiem
{
	class Window;

	class VulkanSurface
	{
	public:
		VulkanSurface(VkInstance instance, const Window& window);
		~VulkanSurface();

		VulkanSurface(const VulkanSurface&) = delete;
		VulkanSurface& operator=(const VulkanSurface&) = delete;

		VkSurfaceKHR handle() const;

	private:
		VkInstance m_instance = VK_NULL_HANDLE;
		VkSurfaceKHR m_surface = VK_NULL_HANDLE;
	};
}