#pragma once

#include <vulkan/vulkan.h>

#include <string_view>

namespace Requiem
{
	// failure => exception with the message and the result name
	void check_vulkan(VkResult result, std::string_view message);
}