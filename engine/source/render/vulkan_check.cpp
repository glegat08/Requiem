#include "render/vulkan_check.h"

#include <vulkan/vk_enum_string_helper.h>

#include <stdexcept>
#include <string>

namespace Requiem
{
	void check_vulkan(VkResult result, std::string_view message)
	{
		if (result == VK_SUCCESS)
			return;

		throw std::runtime_error(std::string(message) + " (" + string_VkResult(result) + ") ");
	}
}