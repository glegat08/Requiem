#include "core/application.h"

namespace Requiem
{
	namespace
	{
		constexpr int WINDOW_WIDTH = 1280;
		constexpr int WINDOW_HEIGHT = 720;

		// true => no tearing, frame rate capped to the screen
		constexpr bool VERTICAL_SYNC = true;
	}

	Application::Application()
		: m_window({ .title = "Requiem Engine", .width = WINDOW_WIDTH, .height = WINDOW_HEIGHT })
		, m_renderer(m_window, VERTICAL_SYNC)
	{
	}

	void Application::run()
	{
		// main loop
		while (!m_window.should_close())
		{
			m_window.poll_events();

			// nothing drawn (minimized window) => asleep until the next event
			if (!m_renderer.draw_frame())
				m_window.wait_events();
		}
	}
}
