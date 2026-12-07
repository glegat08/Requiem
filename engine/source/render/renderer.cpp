#include "render/renderer.h"

#include "core/window.h"
#include "render/vulkan_check.h"
#include "render/vulkan_shader.h"

#include <cstdint>
#include <filesystem>
#include <limits>

// set by cmake => folder of the compiled spir-v files for the current configuration
#ifndef REQUIEM_SHADER_DIRECTORY
#error "REQUIEM_SHADER_DIRECTORY must be defined by the build"
#endif

namespace Requiem
{
	namespace
	{
		// linear color => brighter on screen once converted to srgb
		constexpr VkClearColorValue CLEAR_COLOR = { { 0.10f, 0.20f, 0.40f, 1.0f } };

		constexpr const char* SHADER_DIRECTORY = REQUIEM_SHADER_DIRECTORY;

		struct ImageTransition
		{
			VkImageLayout old_layout = VK_IMAGE_LAYOUT_UNDEFINED;
			VkImageLayout new_layout = VK_IMAGE_LAYOUT_UNDEFINED;
			VkPipelineStageFlags2 source_stage = VK_PIPELINE_STAGE_2_NONE;
			VkAccessFlags2 source_access = VK_ACCESS_2_NONE;
			VkPipelineStageFlags2 destination_stage = VK_PIPELINE_STAGE_2_NONE;
			VkAccessFlags2 destination_access = VK_ACCESS_2_NONE;
		};

		void transition_image(VkCommandBuffer command_buffer, VkImage image, const ImageTransition& transition)
		{
			const VkImageMemoryBarrier2 barrier
			{
				.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
				.srcStageMask = transition.source_stage,
				.srcAccessMask = transition.source_access,
				.dstStageMask = transition.destination_stage,
				.dstAccessMask = transition.destination_access,
				.oldLayout = transition.old_layout,
				.newLayout = transition.new_layout,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.image = image,
				.subresourceRange =
				{
					.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1
				}
			};

			const VkDependencyInfo dependency_info
			{
				.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
				.imageMemoryBarrierCount = 1,
				.pImageMemoryBarriers = &barrier
			};

			vkCmdPipelineBarrier2(command_buffer, &dependency_info);
		}

		bool is_zero(VkExtent2D extent)
		{
			return extent.width == 0 || extent.height == 0;
		}

		bool is_same(VkExtent2D left, VkExtent2D right)
		{
			return left.width == right.width && left.height == right.height;
		}
	}

	Renderer::Renderer(const Window& window, bool vertical_sync)
		: m_window(window)
		, m_instance(window.required_instance_extensions())
		, m_surface(m_instance.handle(), window)
		, m_device(m_instance.handle(), m_surface.handle())
		, m_swapchain(m_device, m_surface.handle(), window.framebuffer_extent(), vertical_sync)
		, m_frames(m_device, static_cast<uint32_t>(m_swapchain.images().size()))
	{
		// minimized at startup => no format yet, pipelines created on the first recreation
		if (m_swapchain.is_ready())
			create_pipelines();
	}

	Renderer::~Renderer()
	{
		// gpu idle => no command buffer still uses the pipelines destroyed next
		// result ignored => a destructor must not throw
		vkDeviceWaitIdle(m_device.handle());
	}

	bool Renderer::draw_frame()
	{
		const VkExtent2D framebuffer_extent = m_window.framebuffer_extent();

		// minimized window => nothing to draw
		if (is_zero(framebuffer_extent))
			return false;

		// resized window, missing or outdated swapchain => rebuilt before drawing
		if (m_swapchain_outdated || !m_swapchain.is_ready() || !is_same(framebuffer_extent, m_swapchain.extent()))
			if (!recreate_swapchain(framebuffer_extent))
				return false;

		const VkDevice device = m_device.handle();
		const FrameResources& frame = m_frames.wait_for_current_frame();

		uint32_t image_index = 0;
		const VkResult acquire_result = vkAcquireNextImageKHR(device, m_swapchain.handle(), std::numeric_limits<uint64_t>::max(), frame.image_available, VK_NULL_HANDLE, &image_index);

		// out of date => no image acquired, semaphore untouched, rebuilt next frame
		if (acquire_result == VK_ERROR_OUT_OF_DATE_KHR)
		{
			m_swapchain_outdated = true;
			return true;
		}

		// suboptimal => image acquired and semaphore signaled, so the frame must still be submitted
		if (acquire_result == VK_SUBOPTIMAL_KHR)
			m_swapchain_outdated = true;
		else
			check_vulkan(acquire_result, "failed to acquire swapchain image");

		record_commands(frame.command_buffer, image_index);

		const VkSemaphore render_finished = m_frames.render_finished(image_index);

		// color output stage => only the color writes wait for the image, earlier stages may start
		const VkSemaphoreSubmitInfo wait_info
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = frame.image_available,
			.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
		};

		const VkSemaphoreSubmitInfo signal_info
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = render_finished,
			.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
		};

		const VkCommandBufferSubmitInfo command_buffer_info
		{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
			.commandBuffer = frame.command_buffer
		};

		const VkSubmitInfo2 submit_info
		{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
			.waitSemaphoreInfoCount = 1,
			.pWaitSemaphoreInfos = &wait_info,
			.commandBufferInfoCount = 1,
			.pCommandBufferInfos = &command_buffer_info,
			.signalSemaphoreInfoCount = 1,
			.pSignalSemaphoreInfos = &signal_info
		};

		// reset only now => an early return above never leaves an unsignaled fence behind
		check_vulkan(vkResetFences(device, 1, &frame.in_flight), "failed to reset frame fence");
		check_vulkan(vkQueueSubmit2(m_device.graphics_queue(), 1, &submit_info, frame.in_flight), "failed to submit frame");

		const VkSwapchainKHR swapchain = m_swapchain.handle();

		const VkPresentInfoKHR present_info
		{
			.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &render_finished,
			.swapchainCount = 1,
			.pSwapchains = &swapchain,
			.pImageIndices = &image_index
		};

		const VkResult present_result = vkQueuePresentKHR(m_device.present_queue(), &present_info);

		// out of date or suboptimal => rebuilt next frame
		if (present_result == VK_ERROR_OUT_OF_DATE_KHR || present_result == VK_SUBOPTIMAL_KHR)
			m_swapchain_outdated = true;
		else
			check_vulkan(present_result, "failed to present swapchain image");

		m_frames.advance();

		return true;
	}

	bool Renderer::recreate_swapchain(VkExtent2D framebuffer_extent)
	{
		// gpu idle => old images and semaphores no longer in use
		check_vulkan(vkDeviceWaitIdle(m_device.handle()), "failed to wait for the device");

		// zero size => kept outdated, retried next frame
		if (!m_swapchain.recreate(framebuffer_extent))
			return false;

		// image count may change => one render finished semaphore per image again
		m_frames.resize_image_semaphores(static_cast<uint32_t>(m_swapchain.images().size()));

		// first valid swapchain or new format (hdr, other monitor) => pipelines rebuilt for it
		if (!m_triangle_pipeline || m_triangle_pipeline->color_format() != m_swapchain.format())
			create_pipelines();

		m_swapchain_outdated = false;

		return true;
	}

	void Renderer::create_pipelines()
	{
		// old pipeline released first => never two alive for the same purpose
		m_triangle_pipeline.reset();

		const std::filesystem::path shader_directory = SHADER_DIRECTORY;

		// shaders released at the end of this function => kept by the pipeline as compiled code
		const VulkanShader vertex_shader(m_device, shader_directory / "triangle.vertex.spv", VK_SHADER_STAGE_VERTEX_BIT);
		const VulkanShader pixel_shader(m_device, shader_directory / "triangle.pixel.spv", VK_SHADER_STAGE_FRAGMENT_BIT);

		m_triangle_pipeline.emplace(m_device, PipelineDescription
			{
				.vertex_shader = vertex_shader,
				.pixel_shader = pixel_shader,
				.color_format = m_swapchain.format()
			});
	}

	void Renderer::record_commands(VkCommandBuffer command_buffer, uint32_t image_index) const
	{
		const VkImage image = m_swapchain.images()[image_index];

		// one time submit => recorded again every frame, driver may optimize
		const VkCommandBufferBeginInfo begin_info
		{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
			.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
		};

		check_vulkan(vkBeginCommandBuffer(command_buffer, &begin_info), "failed to begin command buffer");

		// undefined => previous content discarded, image ready to be written as a color attachment
		// source stage matches the semaphore wait => transition happens after the image is released
		transition_image(command_buffer, image,
			{
				.old_layout = VK_IMAGE_LAYOUT_UNDEFINED,
				.new_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
				.source_stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				.source_access = VK_ACCESS_2_NONE,
				.destination_stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				.destination_access = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
			});

		const VkRenderingAttachmentInfo color_attachment
		{
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = m_swapchain.image_views()[image_index],
			.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
			.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
			.clearValue = {.color = CLEAR_COLOR }
		};

		const VkRenderingInfo rendering_info
		{
			.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
			.renderArea = {.offset = { 0, 0 }, .extent = m_swapchain.extent() },
			.layerCount = 1,
			.colorAttachmentCount = 1,
			.pColorAttachments = &color_attachment
		};

		vkCmdBeginRendering(command_buffer, &rendering_info);

		// no pipeline => only the clear color
		if (m_triangle_pipeline)
		{
			const VkExtent2D extent = m_swapchain.extent();

			// whole image, depth range 0 to 1
			const VkViewport viewport
			{
				.x = 0.0f,
				.y = 0.0f,
				.width = static_cast<float>(extent.width),
				.height = static_cast<float>(extent.height),
				.minDepth = 0.0f,
				.maxDepth = 1.0f
			};

			const VkRect2D scissor
			{
				.offset = { 0, 0 },
				.extent = extent
			};

			vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_triangle_pipeline->handle());
			vkCmdSetViewport(command_buffer, 0, 1, &viewport);
			vkCmdSetScissor(command_buffer, 0, 1, &scissor);

			// 3 vertices, 1 instance, positions from the vertex index
			vkCmdDraw(command_buffer, 3, 1, 0, 0);
		}

		vkCmdEndRendering(command_buffer);

		// color writes finished => image handed to the presentation engine
		transition_image(command_buffer, image,
			{
				.old_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
				.new_layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
				.source_stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				.source_access = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
				.destination_stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				.destination_access = VK_ACCESS_2_NONE
			});

		check_vulkan(vkEndCommandBuffer(command_buffer), "failed to end command buffer");
	}
}