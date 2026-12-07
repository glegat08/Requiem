#include "render/vulkan_pipeline.h"

#include "render/vulkan_check.h"
#include "render/vulkan_device.h"
#include "render/vulkan_shader.h"

#include <array>
#include <cstdint>
#include <stdexcept>

namespace Requiem
{
	VulkanPipeline::VulkanPipeline(const VulkanDevice& device, const PipelineDescription& description)
		: m_device(device)
		, m_color_format(description.color_format)
	{
		// no target format => pipeline incompatible with any rendering
		if (m_color_format == VK_FORMAT_UNDEFINED)
			throw std::invalid_argument("pipeline color format is undefined");

		// shader in the wrong slot => entry point mismatch, driver crash
		if (description.vertex_shader.stage() != VK_SHADER_STAGE_VERTEX_BIT)
			throw std::invalid_argument("pipeline vertex shader is not a vertex stage shader");

		if (description.pixel_shader.stage() != VK_SHADER_STAGE_FRAGMENT_BIT)
			throw std::invalid_argument("pipeline pixel shader is not a fragment stage shader");

		const VkDevice device_handle = m_device.handle();

		try
		{
			// no descriptor sets, no push constants yet => empty layout
			const VkPipelineLayoutCreateInfo layout_info
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO
			};

			check_vulkan(vkCreatePipelineLayout(device_handle, &layout_info, nullptr, &m_layout), "failed to create pipeline layout");

			const std::array<VkPipelineShaderStageCreateInfo, 2> stages
			{ {
				{
					.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
					.stage = description.vertex_shader.stage(),
					.module = description.vertex_shader.handle(),
					.pName = description.vertex_shader.entry_point()
				},
				{
					.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
					.stage = description.pixel_shader.stage(),
					.module = description.pixel_shader.handle(),
					.pName = description.pixel_shader.entry_point()
				}
			} };

			// positions generated in the vertex shader => no vertex buffer
			const VkPipelineVertexInputStateCreateInfo vertex_input
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO
			};

			const VkPipelineInputAssemblyStateCreateInfo input_assembly
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
				.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
				.primitiveRestartEnable = VK_FALSE
			};

			// counts fixed here, values given at record time => no rebuild on resize
			const VkPipelineViewportStateCreateInfo viewport_state
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
				.viewportCount = 1,
				.scissorCount = 1
			};

			// counter clockwise on screen => front face, back faces skipped
			const VkPipelineRasterizationStateCreateInfo rasterization
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
				.depthClampEnable = VK_FALSE,
				.rasterizerDiscardEnable = VK_FALSE,
				.polygonMode = VK_POLYGON_MODE_FILL,
				.cullMode = VK_CULL_MODE_BACK_BIT,
				.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
				.depthBiasEnable = VK_FALSE,
				.lineWidth = 1.0f
			};

			// one sample => no antialiasing yet
			const VkPipelineMultisampleStateCreateInfo multisample
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
				.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
				.sampleShadingEnable = VK_FALSE
			};

			// opaque => color written as is, all four channels
			const VkPipelineColorBlendAttachmentState blend_attachment
			{
				.blendEnable = VK_FALSE,
				.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
			};

			const VkPipelineColorBlendStateCreateInfo color_blend
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
				.logicOpEnable = VK_FALSE,
				.attachmentCount = 1,
				.pAttachments = &blend_attachment
			};

			const std::array<VkDynamicState, 2> dynamic_states
			{
				VK_DYNAMIC_STATE_VIEWPORT,
				VK_DYNAMIC_STATE_SCISSOR
			};

			const VkPipelineDynamicStateCreateInfo dynamic_state
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
				.dynamicStateCount = static_cast<uint32_t>(dynamic_states.size()),
				.pDynamicStates = dynamic_states.data()
			};

			// dynamic rendering => attachment formats given here instead of a render pass
			const VkPipelineRenderingCreateInfo rendering_info
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
				.colorAttachmentCount = 1,
				.pColorAttachmentFormats = &m_color_format
			};

			// no depth stencil state => no depth attachment yet
			const VkGraphicsPipelineCreateInfo pipeline_info
			{
				.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
				.pNext = &rendering_info,
				.stageCount = static_cast<uint32_t>(stages.size()),
				.pStages = stages.data(),
				.pVertexInputState = &vertex_input,
				.pInputAssemblyState = &input_assembly,
				.pViewportState = &viewport_state,
				.pRasterizationState = &rasterization,
				.pMultisampleState = &multisample,
				.pColorBlendState = &color_blend,
				.pDynamicState = &dynamic_state,
				.layout = m_layout
			};

			check_vulkan(vkCreateGraphicsPipelines(device_handle, VK_NULL_HANDLE, 1, &pipeline_info, nullptr, &m_pipeline), "failed to create graphics pipeline");
		}
		catch (...)
		{
			// destructor not called on a throwing constructor => layout released here
			destroy();
			throw;
		}
	}

	VulkanPipeline::~VulkanPipeline()
	{
		destroy();
	}

	VkPipeline VulkanPipeline::handle() const
	{
		return m_pipeline;
	}

	VkPipelineLayout VulkanPipeline::layout() const
	{
		return m_layout;
	}

	VkFormat VulkanPipeline::color_format() const
	{
		return m_color_format;
	}

	void VulkanPipeline::destroy()
	{
		const VkDevice device_handle = m_device.handle();

		// null handles accepted => safe after a partial construction
		vkDestroyPipeline(device_handle, m_pipeline, nullptr);
		vkDestroyPipelineLayout(device_handle, m_layout, nullptr);

		m_pipeline = VK_NULL_HANDLE;
		m_layout = VK_NULL_HANDLE;
	}
}