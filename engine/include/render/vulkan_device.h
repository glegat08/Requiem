#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>

namespace Requiem
{
	class VulkanDevice
	{
	public:
		VulkanDevice(VkInstance instance, VkSurfaceKHR surface);
		~VulkanDevice();

		VulkanDevice(const VulkanDevice&) = delete;
		VulkanDevice& operator=(const VulkanDevice&) = delete;

		VkPhysicalDevice physical_device() const;
		VkDevice handle() const;

		uint32_t graphics_queue_family() const;
		uint32_t present_queue_family() const;
		VkQueue graphics_queue() const;
		VkQueue present_queue() const;

	private:
		VkPhysicalDevice m_physical_device = VK_NULL_HANDLE;
		VkDevice m_device = VK_NULL_HANDLE;

		uint32_t m_graphics_queue_family = 0;
		uint32_t m_present_queue_family = 0;
		VkQueue m_graphics_queue = VK_NULL_HANDLE;
		VkQueue m_present_queue = VK_NULL_HANDLE;
	};
}