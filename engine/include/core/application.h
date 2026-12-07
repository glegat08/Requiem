#pragma once

#include "core/window.h"
#include "render/renderer.h"

namespace Requiem
{
	class Application
	{
	public:
		Application();

		void run();

	private:
		// window first => created before the renderer, destroyed after it
		Window m_window;
		Renderer m_renderer;
	};
}
