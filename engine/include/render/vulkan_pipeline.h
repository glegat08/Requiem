#pragma once

#include <vulkan/vulkan.h>

namespace Requiem
{
	class VulkanDevice;
	class VulkanShader;

	// shaders only needed during creation => may be destroyed once the pipeline exists
	struct PipelineDescription
	{
		const VulkanShader& vertex_shader;
		const VulkanShader& pixel_shader;
		VkFormat color_format = VK_FORMAT_UNDEFINED;
	};

	class VulkanPipeline
	{
	public:
		VulkanPipeline(const VulkanDevice& device, const PipelineDescription& description);
		~VulkanPipeline();

		VulkanPipeline(const VulkanPipeline&) = delete;
		VulkanPipeline& operator=(const VulkanPipeline&) = delete;

		VkPipeline handle() const;
		VkPipelineLayout layout() const;
		VkFormat color_format() const;

	private:
		void destroy();

		const VulkanDevice& m_device;
		VkFormat m_color_format = VK_FORMAT_UNDEFINED;

		VkPipelineLayout m_layout = VK_NULL_HANDLE;
		VkPipeline m_pipeline = VK_NULL_HANDLE;
	};
}