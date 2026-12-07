#include "render/vulkan_device.h"

#include "render/vulkan_check.h"
#include "render/vulkan_enumerate.h"

#include <array>
#include <cstring>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace Requiem
{
	namespace
	{
		constexpr std::array<const char*, 1> REQUIRED_EXTENSIONS = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

		struct QueueFamilies
		{
			std::optional<uint32_t> graphics;
			std::optional<uint32_t> present;
		};

		struct DeviceCandidate
		{
			VkPhysicalDevice physical_device = VK_NULL_HANDLE;
			QueueFamilies queue_families;
			std::string name;
			int score = 0;
		};

		QueueFamilies find_queue_families(VkPhysicalDevice physical_device, VkSurfaceKHR surface)
		{
			uint32_t family_count = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &family_count, nullptr);

			std::vector<VkQueueFamilyProperties> families(family_count);
			vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &family_count, families.data());

			QueueFamilies result;

			for (uint32_t index = 0; index < family_count; ++index)
			{
				if (families[index].queueCount == 0)
					continue;

				const bool has_graphics = (families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;

				VkBool32 has_present = VK_FALSE;

				check_vulkan(vkGetPhysicalDeviceSurfaceSupportKHR(physical_device, index, surface, &has_present), "failed to query present support");

				// one family for both => no ownership transfer between queues
				if (has_graphics && has_present)
					return { index, index };

				if (has_graphics && !result.graphics)
					result.graphics = index;

				if (has_present && !result.present)
					result.present = index;
			}

			return result;
		}

		bool has_extension(const std::vector<VkExtensionProperties>& extensions, const char* name)
		{
			for (const VkExtensionProperties& extension : extensions)
				if (std::strcmp(extension.extensionName, name) == 0)
					return true;

			return false;
		}

		// empty => device suitable
		std::vector<std::string> missing_requirements(VkPhysicalDevice physical_device, VkSurfaceKHR surface, const QueueFamilies& queue_families)
		{
			std::vector<std::string> missing;

			VkPhysicalDeviceProperties properties{};
			vkGetPhysicalDeviceProperties(physical_device, &properties);

			// 1.3 features unknown below 1.3 => no further query
			if (properties.apiVersion < VK_API_VERSION_1_3)
			{
				missing.push_back("vulkan 1.3");
				return missing;
			}

			VkPhysicalDeviceVulkan13Features features_13{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
			VkPhysicalDeviceFeatures2 features{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &features_13 };
			vkGetPhysicalDeviceFeatures2(physical_device, &features);

			if (!features_13.dynamicRendering)
				missing.push_back("dynamic rendering");

			if (!features_13.synchronization2)
				missing.push_back("synchronization2");

			const std::vector<VkExtensionProperties> extensions = enumerate_vulkan<VkExtensionProperties>([physical_device](uint32_t* count, VkExtensionProperties* data)
				{
					return vkEnumerateDeviceExtensionProperties(physical_device, nullptr, count, data);
				}, "failed to list device extensions");

			for (const char* extension : REQUIRED_EXTENSIONS)
				if (!has_extension(extensions, extension))
					missing.push_back(extension);

			if (!queue_families.graphics)
				missing.push_back("graphics queue");

			if (!queue_families.present)
				missing.push_back("present queue");

			const std::vector<VkSurfaceFormatKHR> formats = enumerate_vulkan<VkSurfaceFormatKHR>([physical_device, surface](uint32_t* count, VkSurfaceFormatKHR* data)
				{
					return vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, count, data);
				}, "failed to list surface formats");

			if (formats.empty())
				missing.push_back("surface format");

			const std::vector<VkPresentModeKHR> present_modes = enumerate_vulkan<VkPresentModeKHR>([physical_device, surface](uint32_t* count, VkPresentModeKHR* data)
				{
					return vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, count, data);
				}, "failed to list present modes");

			if (present_modes.empty())
				missing.push_back("present mode");

			return missing;
		}

		int device_type_score(VkPhysicalDeviceType type)
		{
			switch (type)
			{
			case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
				return 4;
			case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
				return 3;
			case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
				return 2;
			case VK_PHYSICAL_DEVICE_TYPE_CPU:
				return 1;
			default:
				return 0;
			}
		}

		std::string join(const std::vector<std::string>& values)
		{
			std::string result;

			for (const std::string& value : values)
			{
				if (!result.empty())
					result += ", ";

				result += value;
			}

			return result;
		}

		DeviceCandidate select_physical_device(VkInstance instance, VkSurfaceKHR surface)
		{
			const std::vector<VkPhysicalDevice> physical_devices = enumerate_vulkan<VkPhysicalDevice>([instance](uint32_t* count, VkPhysicalDevice* data)
				{
					return vkEnumeratePhysicalDevices(instance, count, data);
				}, "failed to list gpus");

			if (physical_devices.empty())
				throw std::runtime_error("no gpu with vulkan support found");

			std::optional<DeviceCandidate> best;
			std::string rejected;

			for (VkPhysicalDevice physical_device : physical_devices)
			{
				VkPhysicalDeviceProperties properties{};
				vkGetPhysicalDeviceProperties(physical_device, &properties);

				const QueueFamilies queue_families = find_queue_families(physical_device, surface);
				const std::vector<std::string> missing = missing_requirements(physical_device, surface, queue_families);

				if (!missing.empty())
				{
					rejected += "\n " + std::string(properties.deviceName) + ": missing " + join(missing);
					continue;
				}

				const int score = device_type_score(properties.deviceType);

				// equal score => first one kept
				if (!best || score > best->score)
					best = DeviceCandidate{ physical_device, queue_families, properties.deviceName, score };
			}

			if (!best)
				throw std::runtime_error("no suitable gpu found:" + rejected);

			return *best;
		}
	}

	VulkanDevice::VulkanDevice(VkInstance instance, VkSurfaceKHR surface)
	{
		const DeviceCandidate candidate = select_physical_device(instance, surface);

		m_physical_device = candidate.physical_device;
		m_graphics_queue_family = *candidate.queue_families.graphics;
		m_present_queue_family = *candidate.queue_families.present;

		std::cout << "[vulkan] gpu: " << candidate.name << '\n';

		constexpr float QUEUE_PRIORITY = 1.0f;

		std::vector<VkDeviceQueueCreateInfo> queue_infos;
		queue_infos.push_back({
			.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
			.queueFamilyIndex = m_graphics_queue_family,
			.queueCount = 1,
			.pQueuePriorities = &QUEUE_PRIORITY
			});

		// distinct families => one queue each
		if (m_present_queue_family != m_graphics_queue_family)
			queue_infos.push_back({
				.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
				.queueFamilyIndex = m_present_queue_family,
				.queueCount = 1,
				.pQueuePriorities = &QUEUE_PRIORITY
			});

		const VkPhysicalDeviceVulkan13Features features_13
		{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
			.synchronization2 = VK_TRUE,
			.dynamicRendering = VK_TRUE
		};

		const VkDeviceCreateInfo device_info
		{
			.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
			.pNext = &features_13,
			.queueCreateInfoCount = static_cast<uint32_t>(queue_infos.size()),
			.pQueueCreateInfos = queue_infos.data(),
			.enabledExtensionCount = static_cast<uint32_t>(REQUIRED_EXTENSIONS.size()),
			.ppEnabledExtensionNames = REQUIRED_EXTENSIONS.data()
		};

		check_vulkan(vkCreateDevice(m_physical_device, &device_info, nullptr, &m_device), "failed to create vulkan device");

		vkGetDeviceQueue(m_device, m_graphics_queue_family, 0, &m_graphics_queue);
		vkGetDeviceQueue(m_device, m_present_queue_family, 0, &m_present_queue);
	}

	VulkanDevice::~VulkanDevice()
	{
		vkDestroyDevice(m_device, nullptr);
	}

	VkPhysicalDevice VulkanDevice::physical_device() const
	{
		return m_physical_device;
	}

	VkDevice VulkanDevice::handle() const
	{
		return m_device;
	}

	uint32_t VulkanDevice::graphics_queue_family() const
	{
		return m_graphics_queue_family;
	}

	uint32_t VulkanDevice::present_queue_family() const
	{
		return m_present_queue_family;
	}

	VkQueue VulkanDevice::graphics_queue() const
	{
		return m_graphics_queue;
	}

	VkQueue VulkanDevice::present_queue() const
	{
		return m_present_queue;
	}
}