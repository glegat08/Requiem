#pragma once

#include <vulkan/vulkan.h>

#include <filesystem>

namespace Requiem
{
	class VulkanDevice;

	// spir-v file loaded, checked and turned into a shader module
	class VulkanShader
	{
	public:
		VulkanShader(const VulkanDevice& device, const std::filesystem::path& path, VkShaderStageFlagBits stage);
		~VulkanShader();

		VulkanShader(const VulkanShader&) = delete;
		VulkanShader& operator=(const VulkanShader&) = delete;

		VkShaderModule handle() const;
		VkShaderStageFlagBits stage() const;
		const char* entry_point() const;

	private:
		const VulkanDevice& m_device;
		VkShaderStageFlagBits m_stage = VK_SHADER_STAGE_VERTEX_BIT;
		VkShaderModule m_module = VK_NULL_HANDLE;
	};
}