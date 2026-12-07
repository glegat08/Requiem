#pragma once

#include <vulkan/vulkan.h>

#include <vector>

namespace Requiem
{
	class VulkanDevice;

	class VulkanSwapchain
	{
	public:
		VulkanSwapchain(const VulkanDevice& device, VkSurfaceKHR surface, VkExtent2D framebuffer_extent, bool vertical_sync);
		~VulkanSwapchain();

		VulkanSwapchain(const VulkanSwapchain&) = delete;
		VulkanSwapchain& operator=(const VulkanSwapchain&) = delete;

		// zero size => current swapchain kept, false
		bool recreate(VkExtent2D framebuffer_extent);

		bool is_ready() const;
		VkSwapchainKHR handle() const;
		VkFormat format() const;
		VkExtent2D extent() const;
		const std::vector<VkImage>& images() const;
		const std::vector<VkImageView>& image_views() const;

	private:
		void destroy_image_views();

		const VulkanDevice& m_device;
		VkSurfaceKHR m_surface = VK_NULL_HANDLE;
		bool m_vertical_sync = true;

		VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
		VkFormat m_format = VK_FORMAT_UNDEFINED;
		VkExtent2D m_extent{};
		std::vector<VkImage> m_images;
		std::vector<VkImageView> m_image_views;
	};
}