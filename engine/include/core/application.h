#pragma once

#include "core/window.h"
#include "render/vulkan_instance.h"

namespace Requiem
{
	class Application
	{
	public:
		Application();

		void run();

	private:
		Window m_window;
		VulkanInstance m_vulkan_instance;
	};
}