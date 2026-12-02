#pragma once

#include "core/window.h"

namespace Requiem
{
	class Application
	{
	public:
		Application();

		void run();

	private:
		Window m_window;
	};
}