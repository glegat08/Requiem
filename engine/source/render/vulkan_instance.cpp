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
			uint32_t layer_count = 0;
			vkEnumerateInstanceLayerProperties(&layer_count, nullptr);

			std::vector<VkLayerProperties> layers(layer_count);
			vkEnumerateInstanceLayerProperties(&layer_count, layers.data());

			for (const VkLayerProperties& layer : layers)
				if (std::strcmp(layer.layerName, layer_name) == 0)
					return true;

			return false;
		}
	}
}