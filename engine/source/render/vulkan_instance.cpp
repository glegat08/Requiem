#include "render/vulkan_instance.h"

#include "render/vulkan_check.h"
#include "render/vulkan_enumerate.h"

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

		// lower => loader and layer details shown too
		constexpr VkDebugUtilsMessageSeverityFlagBitsEXT MINIMUM_SEVERITY = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;

		bool is_layer_available(const char* layer_name)
		{
			const std::vector<VkLayerProperties> layers = enumerate_vulkan<VkLayerProperties>([](uint32_t* count,
				VkLayerProperties* data)
				{
					return vkEnumerateInstanceLayerProperties(count, data);
				}, "failed to list vulkan layers");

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



		VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
			VkDebugUtilsMessageTypeFlagsEXT type, const VkDebugUtilsMessengerCallbackDataEXT* callback_data, void*)
		{
			std::ostream& stream = severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT ? std::cerr : std::cout;
			stream << "[vulkan " << severity_label(severity) << ' ' << type_label(type) << "] " << callback_data->pMessage << '\n';

			// false => vulkan call not aborted
			return VK_FALSE;
		}

		VkDebugUtilsMessageSeverityFlagsEXT severities_from(VkDebugUtilsMessageSeverityFlagBitsEXT minimum)
		{
			constexpr VkDebugUtilsMessageSeverityFlagsEXT ALL_SEVERITIES =
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

			// severity bits sorted => every bit below the minimum cleared
			return ALL_SEVERITIES & ~(static_cast<VkDebugUtilsMessageSeverityFlagsEXT>(minimum) - 1);
		}

		VkDebugUtilsMessengerCreateInfoEXT debug_messenger_info()
		{
			return
			{
				.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
				.messageSeverity = severities_from(MINIMUM_SEVERITY),
				.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
							   VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
							   VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
				.pfnUserCallback = debug_callback
			};
		}
	}

	VulkanInstance::VulkanInstance(const std::vector<const char*>& required_extensions)
	{
		if (instance_version() < VK_API_VERSION_1_3)
			throw std::runtime_error("vulkan 1.3 not supported by the installed loader");

		std::vector<const char*> extensions = required_extensions;
		std::vector<const char*> layers;

		if constexpr (ENABLE_VALIDATION)
		{
			if (!is_layer_available(VALIDATION_LAYER))
				throw std::runtime_error("vulkan validation layer not available");

			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
			layers.push_back(VALIDATION_LAYER);
		}

		const VkApplicationInfo application_info
		{
			.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
			.pApplicationName = "Requiem Engine",
			.applicationVersion = VK_MAKE_API_VERSION(0, 0, 1, 0),
			.pEngineName = "Requiem Engine",
			.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0),
			.apiVersion = VK_API_VERSION_1_3
		};

		// messenger chained => instance creation validated too
		const VkDebugUtilsMessengerCreateInfoEXT messenger_info = debug_messenger_info();

		const VkInstanceCreateInfo instance_info
		{
			.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
			.pNext = ENABLE_VALIDATION ? &messenger_info : nullptr,
			.pApplicationInfo = &application_info,
			.enabledLayerCount = static_cast<uint32_t>(layers.size()),
			.ppEnabledLayerNames = layers.data(),
			.enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
			.ppEnabledExtensionNames = extensions.data()
		};

		check_vulkan(vkCreateInstance(&instance_info, nullptr, &m_instance), "failed to create vulkan instance");

		if constexpr (!ENABLE_VALIDATION)
			return;

		// extension function => loaded at runtime
		const auto create_messenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT"));
		const VkResult result = create_messenger ? create_messenger(m_instance, &messenger_info, nullptr, &m_debug_messenger) : VK_ERROR_EXTENSION_NOT_PRESENT;

		// constructor failure => destructor never called
		if (result != VK_SUCCESS)
			vkDestroyInstance(m_instance, nullptr);

		check_vulkan(result, "failed to create vulkan debug messenger");
	}

	VulkanInstance::~VulkanInstance()
	{
		if (m_debug_messenger != VK_NULL_HANDLE)
		{
			const auto destroy_messenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT"));

			if (destroy_messenger)
				destroy_messenger(m_instance, m_debug_messenger, nullptr);
		}

		vkDestroyInstance(m_instance, nullptr);
	}

	VkInstance VulkanInstance::handle() const
	{
		return m_instance;
	}
}