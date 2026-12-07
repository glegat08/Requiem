#pragma once

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <vector>

namespace Requiem
{
	class VulkanDevice;

	struct FrameResources
	{
		VkCommandPool command_pool = VK_NULL_HANDLE;
		VkCommandBuffer command_buffer = VK_NULL_HANDLE;
		VkSemaphore image_available = VK_NULL_HANDLE;
		VkFence in_flight = VK_NULL_HANDLE;
	};

	class VulkanFrames
	{
	public:
		// cpu ahead of the gpu by at most this many frames
		static constexpr uint32_t FRAMES_IN_FLIGHT = 2;

		VulkanFrames(const VulkanDevice& device, uint32_t swapchain_image_count);
		~VulkanFrames();

		VulkanFrames(const VulkanFrames&) = delete;
		VulkanFrames& operator=(const VulkanFrames&) = delete;

		// fence waited, command pool reset => frame ready to record
		const FrameResources& wait_for_current_frame();
		void advance();
		uint32_t current_frame_index() const;

		// one per swapchain image => reused only once that image is presented again
		VkSemaphore render_finished(uint32_t image_index) const;
		void resize_image_semaphores(uint32_t swapchain_image_count);

	private:
		void create_frame(FrameResources& frame);
		void destroy_frames();
		void destroy_image_semaphores();

		const VulkanDevice& m_device;
		std::array<FrameResources, FRAMES_IN_FLIGHT> m_frames{};
		std::vector<VkSemaphore> m_render_finished;
		uint32_t m_current_frame = 0;
	};
}
