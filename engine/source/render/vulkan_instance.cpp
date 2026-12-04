#include "render/vulkan_instance.h"

#include "render/vulkan_check.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace Requiem
{
	namespace
	{
#ifdef NDEBUG
		constexpr bool ENABLE_VALIDATION = false;
#else
		constexpr bool ENABLE_VALIDATION = true;
#endif

		constexpr const char* VALIDATION_LAYER = "VK_LAYER_KHRONOS_validation";

		bool is_layer_available(const char* layer_name)
		{
			std::vector<VkLayerProperties> layers;
			VkResult result = VK_INCOMPLETE;

			// layer list changed between both calls => incomplete, retry
			while (result == VK_INCOMPLETE)
			{
				uint32_t layer_count = 0;

				check_vulkan(vkEnumerateInstanceLayerProperties(&layer_count, nullptr), "failed to count vulkan layers");

				layers.resize(layer_count);
				result = vkEnumerateInstanceLayerProperties(&layer_count, layers.data());
				layers.resize(layer_count);
			}

			check_vulkan(result, "failed to list vulkan layers");

			for (const VkLayerProperties& layer : layers)
				if (std::strcmp(layer.layerName, layer_name) == 0)
					return true;

			return false;
		}

		uint32_t instance_version()
		{
			// missing function => vulkan 1.0 loader
			const auto enumerate_version = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));

			if (!enumerate_version)
				return VK_API_VERSION_1_0;

			uint32_t version = VK_API_VERSION_1_0;
			check_vulkan(enumerate_version(&version), "failed to query vulkan version");

			return version;
		}

		const char* severity_label(VkDebugUtilsMessageSeverityFlagBitsEXT severity)
		{
			switch (severity)
			{
			case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
				return "verbose";
			case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
				return "info";
			case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
				return "warning";
			case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
				return "error";
			default:
				return "unknown";
			}
		}

		const char* type_label(VkDebugUtilsMessageTypeFlagsEXT type)
		{
			if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
				return "validation";

			if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)
				return "performance";

			return "general";
		}
	}
}