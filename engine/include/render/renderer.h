#pragma once

#include "render/vulkan_device.h"
#include "render/vulkan_frames.h"
#include "render/vulkan_instance.h"
#include "render/vulkan_pipeline.h"
#include "render/vulkan_surface.h"
#include "render/vulkan_swapchain.h"

#include <vulkan/vulkan.h>

#include <optional>

namespace Requiem
{
	class Window;

	class Renderer
	{
	public:
		Renderer(const Window& window, bool vertical_sync);
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;

		// nothing drawn (minimized window) => false
		bool draw_frame();

	private:
		bool recreate_swapchain(VkExtent2D framebuffer_extent);
		void create_pipelines();
		void record_commands(VkCommandBuffer command_buffer, uint32_t image_index) const;

		const Window& m_window;

		// declaration order => creation order, destroyed in reverse
		VulkanInstance m_instance;
		VulkanSurface m_surface;
		VulkanDevice m_device;
		VulkanSwapchain m_swapchain;
		VulkanFrames m_frames;

		// empty until the swapchain format is known (window minimized at startup)
		std::optional<VulkanPipeline> m_triangle_pipeline;

		bool m_swapchain_outdated = false;
	};
}