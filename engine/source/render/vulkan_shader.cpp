#include "render/vulkan_shader.h"

#include "render/vulkan_check.h"
#include "render/vulkan_device.h"

#include <spirv-headers/spirv.h>
#include <vulkan/vk_enum_string_helper.h>

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace Requiem
{
	namespace
	{
		// magic, version, generator, bound, schema => instructions start after these words
		constexpr size_t SPIRV_HEADER_WORD_COUNT = 5;

		// entry point name given to dxc with -E
		constexpr std::string_view SHADER_ENTRY_POINT = "main";

		std::vector<uint32_t> load_spirv(const std::filesystem::path& path)
		{
			// opened at the end => size known without a separate query
			std::ifstream file(path, std::ios::binary | std::ios::ate);

			if (!file)
				throw std::runtime_error("shader not found: " + path.string() + " (build the engine project)");

			const std::streamsize size = file.tellg();

			// spir-v is a stream of 32 bit words => empty or truncated file rejected
			if (size <= 0 || size % sizeof(uint32_t) != 0)
				throw std::runtime_error("invalid shader file size: " + path.string());

			// uint32_t storage => words correctly aligned for vulkan
			std::vector<uint32_t> code(static_cast<size_t>(size) / sizeof(uint32_t));

			file.seekg(0);

			if (!file.read(reinterpret_cast<char*>(code.data()), size))
				throw std::runtime_error("failed to read shader: " + path.string());

			return code;
		}

		SpvExecutionModel execution_model(VkShaderStageFlagBits stage)
		{
			switch (stage)
			{
			case VK_SHADER_STAGE_VERTEX_BIT:
				return SpvExecutionModelVertex;
			case VK_SHADER_STAGE_FRAGMENT_BIT:
				return SpvExecutionModelFragment;
			case VK_SHADER_STAGE_COMPUTE_BIT:
				return SpvExecutionModelGLCompute;
			default:
				throw std::invalid_argument(std::string("unsupported shader stage: ") + string_VkShaderStageFlagBits(stage));
			}
		}

		// literal string stored in the words [first, last) (last is exclude) => read up to its null terminator
		std::string_view spirv_string(const std::vector<uint32_t>& code, size_t first, size_t last)
		{
			const std::string_view bytes(reinterpret_cast<const char*>(code.data() + first), (last - first) * sizeof(uint32_t));

			return bytes.substr(0, bytes.find('\0'));
		}

		// vulkan never validates spir-v => corrupted or wrong file rejected here instead of crashing the driver
		void check_spirv(const std::vector<uint32_t>& code, VkShaderStageFlagBits stage, const std::filesystem::path& path)
		{
			if (code.size() < SPIRV_HEADER_WORD_COUNT)
				throw std::runtime_error("shader file too small for a spir-v header: " + path.string());

			// wrong magic => not spir-v (text file, dxil, other endianness)
			if (code.front() != SpvMagicNumber)
				throw std::runtime_error("not a spir-v file: " + path.string());

			const SpvExecutionModel expected_model = execution_model(stage);

			bool entry_point_found = false;
			size_t function_count = 0;
			size_t function_end_count = 0;

			// each instruction: word count in the high half of its first word, opcode in the low half
			for (size_t index = SPIRV_HEADER_WORD_COUNT; index < code.size();)
			{
				const size_t word_count = code[index] >> SpvWordCountShift;
				const uint32_t opcode = code[index] & SpvOpCodeMask;

				// zero length => endless loop, past the end => truncated file
				if (word_count == 0 || word_count > code.size() - index)
					throw std::runtime_error("corrupted or truncated spir-v: " + path.string());

				// entry point words: opcode, execution model, function id, name
				if (opcode == SpvOpEntryPoint && word_count > 3 && code[index + 1] == static_cast<uint32_t>(expected_model) && spirv_string(code, index + 3, index + word_count) == SHADER_ENTRY_POINT)
					entry_point_found = true;
				else if (opcode == SpvOpFunction)
					++function_count;
				else if (opcode == SpvOpFunctionEnd)
					++function_end_count;

				index += word_count;
			}

			// cut between two instructions => a function body left open or missing
			if (function_count == 0 || function_count != function_end_count)
				throw std::runtime_error("truncated spir-v: " + path.string());

			// pixel shader given as vertex shader, other entry point name
			if (!entry_point_found)
				throw std::runtime_error("no '" + std::string(SHADER_ENTRY_POINT) + "' entry point for " + string_VkShaderStageFlagBits(stage) + " in " + path.string());
		}
	}

	
	VulkanShader::VulkanShader(const VulkanDevice& device, const std::filesystem::path& path, VkShaderStageFlagBits stage)
		: m_device(device)
		, m_stage(stage)
	{
		const std::vector<uint32_t> code = load_spirv(path);

		check_spirv(code, stage, path);

		const VkShaderModuleCreateInfo create_info
		{
			.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
			.codeSize = code.size() * sizeof(uint32_t),
			.pCode = code.data()
		};

		check_vulkan(vkCreateShaderModule(m_device.handle(), &create_info, nullptr, &m_module), "failed to create shader module from " + path.string());
	}

	VulkanShader::~VulkanShader()
	{
		vkDestroyShaderModule(m_device.handle(), m_module, nullptr);
	}

	VkShaderModule VulkanShader::handle() const
	{
		return m_module;
	}

	VkShaderStageFlagBits VulkanShader::stage() const
	{
		return m_stage;
	}

	const char* VulkanShader::entry_point() const
	{
		// string_view built from a literal => null terminated, usable by vulkan
		return SHADER_ENTRY_POINT.data();
	}
}