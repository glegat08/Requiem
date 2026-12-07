#include "render/vulkan_swapchain.h"

#include "render/vulkan_check.h"
#include "render/vulkan_device.h"
#include "render/vulkan_enumerate.h"

#include <vulkan/vk_enum_string_helper.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace Requiem
{
	namespace
	{
		VkSurfaceFormatKHR choose_surface_format(const std::vector<VkSurfaceFormatKHR>& formats)
		{
			constexpr std::array<VkFormat, 2> PREFERRED_FORMATS =
			{ VK_FORMAT_B8G8R8A8_SRGB, VK_FORMAT_R8G8B8A8_SRGB };

			if (formats.empty())
				throw std::runtime_error("surface has no format");

			// single undefined format => any format allowed
			if (formats.size() == 1 && formats.front().format == VK_FORMAT_UNDEFINED)
				return { PREFERRED_FORMATS.front(), VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };

			for (VkFormat preferred : PREFERRED_FORMATS)
				for (const VkSurfaceFormatKHR& format : formats)
					if (format.format == preferred && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
						return format;

			// no srgb format => first one, colors not gamma corrected
			return formats.front();
		}

		VkPresentModeKHR choose_present_mode(const std::vector<VkPresentModeKHR>& present_modes, bool vertical_sync)
		{
			// fifo always available => vertical sync
			if (vertical_sync)
				return VK_PRESENT_MODE_FIFO_KHR;

			// mailbox => no tearing, immediate => tearing
			constexpr std::array<VkPresentModeKHR, 2> PREFERRED_MODES =
			{ VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR };

			for (VkPresentModeKHR preferred : PREFERRED_MODES)
				if (std::find(present_modes.begin(), present_modes.end(), preferred) != present_modes.end())
					return preferred;

			return VK_PRESENT_MODE_FIFO_KHR;
		}

		VkExtent2D choose_extent(const VkSurfaceCapabilitiesKHR& capabilities, VkExtent2D framebuffer_extent)
		{
			// size fixed by the surface => must be used
			if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
				return capabilities.currentExtent;

			return
			{
				std::clamp(framebuffer_extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
				std::clamp(framebuffer_extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
			};
		}

		uint32_t choose_image_count(const VkSurfaceCapabilitiesKHR& capabilities)
		{
			// one more than the minimum => no wait on the driver
			const uint32_t image_count = capabilities.minImageCount + 1;

			// zero maximum => no limit
			if (capabilities.maxImageCount > 0 && image_count > capabilities.maxImageCount)
				return capabilities.maxImageCount;

			return image_count;
		}

		VkCompositeAlphaFlagBitsKHR choose_composite_alpha(VkCompositeAlphaFlagsKHR supported)
		{
			constexpr std::array<VkCompositeAlphaFlagBitsKHR, 4> PREFERRED_MODES =
			{
				VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
				VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
				VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
				VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
			};

			for (VkCompositeAlphaFlagBitsKHR mode : PREFERRED_MODES)
				if (supported & mode)
					return mode;

			throw std::runtime_error("surface has no composite alpha mode");
		}
	}

	VulkanSwapchain::VulkanSwapchain(const VulkanDevice& device, VkSurfaceKHR surface, VkExtent2D framebuffer_extent, bool vertical_sync)
		: m_device(device)
		, m_surface(surface)
		, m_vertical_sync(vertical_sync)
	{
		// constructor failure => destructor never called, partial objects destroyed here
		try
		{
			recreate(framebuffer_extent);
		}
		catch (...)
		{
			destroy_image_views();
			vkDestroySwapchainKHR(m_device.handle(), m_swapchain, nullptr);
			throw;
		}
	}

	VulkanSwapchain::~VulkanSwapchain()
	{
		destroy_image_views();
		vkDestroySwapchainKHR(m_device.handle(), m_swapchain, nullptr);
	}

	bool VulkanSwapchain::recreate(VkExtent2D framebuffer_extent)
	{
		const VkPhysicalDevice physical_device = m_device.physical_device();

		VkSurfaceCapabilitiesKHR capabilities{};

		check_vulkan(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, m_surface, &capabilities), "failed to query surface capabilities");

		const VkExtent2D extent = choose_extent(capabilities, framebuffer_extent);

		// minimized window => nothing to present
		if (extent.width == 0 || extent.height == 0)
			return false;

		const std::vector<VkSurfaceFormatKHR> formats =
			enumerate_vulkan<VkSurfaceFormatKHR>([physical_device, this](uint32_t* count, VkSurfaceFormatKHR* data)
				{
					return vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, m_surface, count, data);
				}, "failed to list surface formats");

		const std::vector<VkPresentModeKHR> present_modes =
			enumerate_vulkan<VkPresentModeKHR>([physical_device, this](uint32_t* count, VkPresentModeKHR* data)
				{
					return vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, m_surface, count, data);
				}, "failed to list present modes");

		const VkSurfaceFormatKHR surface_format = choose_surface_format(formats);
		const VkPresentModeKHR present_mode = choose_present_mode(present_modes, m_vertical_sync);

		// transfer destination => blit and copy into the image later
		VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		if (capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)
			usage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;

		// distinct families => images shared by both queues
		const std::array<uint32_t, 2> queue_families = { m_device.graphics_queue_family(), m_device.present_queue_family() };
		const bool shared = queue_families[0] != queue_families[1];

		const VkSwapchainCreateInfoKHR swapchain_info
		{
			.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
			.surface = m_surface,
			.minImageCount = choose_image_count(capabilities),
			.imageFormat = surface_format.format,
			.imageColorSpace = surface_format.colorSpace,
			.imageExtent = extent,
			.imageArrayLayers = 1,
			.imageUsage = usage,
			.imageSharingMode = shared ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE,
			.queueFamilyIndexCount = shared ? static_cast<uint32_t>(queue_families.size()) : 0,
			.pQueueFamilyIndices = shared ? queue_families.data() : nullptr,
			.preTransform = capabilities.currentTransform,
			.compositeAlpha = choose_composite_alpha(capabilities.supportedCompositeAlpha),
			.presentMode = present_mode,
			.clipped = VK_TRUE,
			.oldSwapchain = m_swapchain
		};

		VkSwapchainKHR swapchain = VK_NULL_HANDLE;
		check_vulkan(vkCreateSwapchainKHR(m_device.handle(), &swapchain_info, nullptr, &swapchain), "failed to create swapchain");

		// old swapchain retired => destroyed, gpu must no longer use its images
		destroy_image_views();
		vkDestroySwapchainKHR(m_device.handle(), m_swapchain, nullptr);

		m_swapchain = swapchain;
		m_format = surface_format.format;
		m_extent = extent;

		m_images = enumerate_vulkan<VkImage>([this](uint32_t* count, VkImage* data)
			{
				return vkGetSwapchainImagesKHR(m_device.handle(), m_swapchain, count, data);
			}, "failed to list swapchain images");

		for (VkImage image : m_images)
		{
			const VkImageViewCreateInfo view_info
			{
				.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.image = image,
				.viewType = VK_IMAGE_VIEW_TYPE_2D,
				.format = m_format,
				.subresourceRange =
					{
						.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel = 0,
						.levelCount = 1,
						.baseArrayLayer = 0,
						.layerCount = 1
					}
			};

			VkImageView image_view = VK_NULL_HANDLE;
			check_vulkan(vkCreateImageView(m_device.handle(), &view_info, nullptr, &image_view), "failed to create swapchain image view");

			m_image_views.push_back(image_view);
		}

		std::cout << "[vulkan] swapchain: " << m_extent.width << 'x' << m_extent.height << ", " << m_images.size() << " images, " << string_VkFormat(m_format) 
			<< ", " << string_VkPresentModeKHR(present_mode) << '\n';

		return true;
	}

	bool VulkanSwapchain::is_ready() const
	{
		return m_swapchain != VK_NULL_HANDLE;
	}

	VkSwapchainKHR VulkanSwapchain::handle() const
	{
		return m_swapchain;
	}

	VkFormat VulkanSwapchain::format() const
	{
		return m_format;
	}

	VkExtent2D VulkanSwapchain::extent() const
	{
		return m_extent;
	}

	const std::vector<VkImage>& VulkanSwapchain::images() const
	{
		return m_images;
	}

	const std::vector<VkImageView>& VulkanSwapchain::image_views() const
	{
		return m_image_views;
	}

	void VulkanSwapchain::destroy_image_views()
	{
		for (VkImageView image_view : m_image_views)
			vkDestroyImageView(m_device.handle(), image_view, nullptr);

		m_image_views.clear();
	}
}