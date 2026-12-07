#include "render/vulkan_frames.h"

#include "render/vulkan_check.h"
#include "render/vulkan_device.h"

#include <limits>

namespace Requiem
{
	namespace
	{
		VkSemaphore create_semaphore(VkDevice device)
		{
			const VkSemaphoreCreateInfo semaphore_info{ .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };

			VkSemaphore semaphore = VK_NULL_HANDLE;
			check_vulkan(vkCreateSemaphore(device, &semaphore_info, nullptr, &semaphore), "failed to create semaphore");

			return semaphore;
		}
	}

	VulkanFrames::VulkanFrames(const VulkanDevice& device, uint32_t swapchain_image_count)
		: m_device(device)
	{
		// constructor failure => destructor never called, partial objects destroyed here
		try
		{
			for (FrameResources& frame : m_frames)
				create_frame(frame);

			resize_image_semaphores(swapchain_image_count);
		}
		catch (...)
		{
			destroy_image_semaphores();
			destroy_frames();
			throw;
		}
	}

	VulkanFrames::~VulkanFrames()
	{
		// objects still used by the gpu => cannot be destroyed
		// result ignored => destructor cannot throw, lost device still destroyable
		vkDeviceWaitIdle(m_device.handle());

		destroy_image_semaphores();
		destroy_frames();
	}

	const FrameResources& VulkanFrames::wait_for_current_frame()
	{
		const FrameResources& frame = m_frames[m_current_frame];
		const VkDevice device = m_device.handle();

		// gpu done with this frame => its command buffer and semaphore reusable
		check_vulkan(vkWaitForFences(device, 1, &frame.in_flight, VK_TRUE, std::numeric_limits<uint64_t>::max()), "failed to wait for frame fence");

		// every command buffer of the pool back to the initial state
		check_vulkan(vkResetCommandPool(device, frame.command_pool, 0), "failed to reset command pool");

		return frame;
	}

	void VulkanFrames::advance()
	{
		m_current_frame = (m_current_frame + 1) % FRAMES_IN_FLIGHT;
	}

	uint32_t VulkanFrames::current_frame_index() const
	{
		return m_current_frame;
	}

	VkSemaphore VulkanFrames::render_finished(uint32_t image_index) const
	{
		// out of range => exception instead of a garbage handle
		return m_render_finished.at(image_index);
	}

	void VulkanFrames::resize_image_semaphores(uint32_t swapchain_image_count)
	{
		// caller => previous presents finished
		destroy_image_semaphores();

		// reserved => push_back cannot throw and leak a created semaphore
		m_render_finished.reserve(swapchain_image_count);

		for (uint32_t index = 0; index < swapchain_image_count; ++index)
			m_render_finished.push_back(create_semaphore(m_device.handle()));
	}

	void VulkanFrames::create_frame(FrameResources& frame)
	{
		const VkDevice device = m_device.handle();

		// transient => short-lived buffers, re-recorded every frame
		const VkCommandPoolCreateInfo pool_info
		{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
			.queueFamilyIndex = m_device.graphics_queue_family()
		};

		check_vulkan(vkCreateCommandPool(device, &pool_info, nullptr, &frame.command_pool), "failed to create command pool");

		const VkCommandBufferAllocateInfo buffer_info
		{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = frame.command_pool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1
		};

		check_vulkan(vkAllocateCommandBuffers(device, &buffer_info, &frame.command_buffer), "failed to allocate command buffer");

		frame.image_available = create_semaphore(device);

		// signaled at creation => first wait returns immediately
		const VkFenceCreateInfo fence_info
		{
			.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
			.flags = VK_FENCE_CREATE_SIGNALED_BIT
		};

		check_vulkan(vkCreateFence(device, &fence_info, nullptr, &frame.in_flight), "failed to create fence");
	}

	void VulkanFrames::destroy_frames()
	{
		const VkDevice device = m_device.handle();

		// null handles ignored by vulkan => safe on a partially created frame
		for (FrameResources& frame : m_frames)
		{
			vkDestroyFence(device, frame.in_flight, nullptr);
			vkDestroySemaphore(device, frame.image_available, nullptr);

			// command buffer freed with its pool
			vkDestroyCommandPool(device, frame.command_pool, nullptr);

			frame = {};
		}
	}

	void VulkanFrames::destroy_image_semaphores()
	{
		for (VkSemaphore semaphore : m_render_finished)
			vkDestroySemaphore(m_device.handle(), semaphore, nullptr);

		m_render_finished.clear();
	}
}
