#include "render/vulkan_surface.h"

#include "core/window.h"

namespace Requiem
{
	VulkanSurface::VulkanSurface(VkInstance instance, const Window& window)
		: m_instance(instance)
		, m_surface(window.create_surface(instance))
	{
	}

	VulkanSurface::~VulkanSurface()
	{
		vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
	}

	VkSurfaceKHR VulkanSurface::handle() const
	{
		return m_surface;
	}
}