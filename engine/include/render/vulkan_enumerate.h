#pragma once

#include "render/vulkan_check.h"

#include <cstdint>
#include <string_view>
#include <vector>

namespace Requiem
{
	// list changed between both calls => incomplete, retried
	template <typename Item, typename Enumerator>
	std::vector<Item> enumerate_vulkan(Enumerator enumerator, std::string_view message)
	{
		std::vector<Item> items;
		VkResult result = VK_INCOMPLETE;

		while (result == VK_INCOMPLETE)
		{
			uint32_t count = 0;
			check_vulkan(enumerator(&count, nullptr), message);

			items.resize(count);
			result = enumerator(&count, items.data());
			items.resize(count);
		}

		check_vulkan(result, message);

		return items;
	}
}