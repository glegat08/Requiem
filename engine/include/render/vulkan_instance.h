#pragma once

#include <vulkan/vulkan.h>

#include <vector>

namespace Requiem
{
	class VulkanInstance
	{
	public:
		explicit VulkanInstance(const std::vector<const char*>& required_extensions);
		~VulkanInstance();

		VulkanInstance(const VulkanInstance&) = delete;
		VulkanInstance& operator=(const VulkanInstance&) = delete;

		VkInstance handle() const;

	private:
		VkInstance m_instance = VK_NULL_HANDLE;
		VkDebugUtilsMessengerEXT m_debug_messenger = VK_NULL_HANDLE;
	};
}