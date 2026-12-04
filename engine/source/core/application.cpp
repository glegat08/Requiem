#include "core/application.h"

namespace Requiem
{
	namespace
	{
		constexpr int WINDOW_WIDTH = 1280;
		constexpr int WINDOW_HEIGHT = 720;
	}

	Application::Application()
		: m_window({ .title = "Requiem", .width = WINDOW_WIDTH, .height = WINDOW_HEIGHT })
		, m_vulkan_instance(m_window.required_instance_extensions())
	{
	}

	void Application::run()
	{
		// main loop
		while (!m_window.should_close())
			m_window.poll_events();
	}
}