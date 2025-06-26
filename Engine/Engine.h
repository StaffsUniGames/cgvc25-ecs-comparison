#pragma once
#include "Renderer.h"
#include "Window.h"
#include "Events.h"
#include "Mathematics.h"
#include <thread>

namespace Weave
{
	struct CellData
	{
		bool isLive;
		uint16_t ID;
		uint16_t neighbourIDs[8];
	};

	class Engine
	{
	private:
		Renderer* renderer;
		Window* window;

		bool windowMinimised;
		bool windowClosed;

		bool HandleWindowClosed();
		bool HandleWindowMinimised(bool minimised);
		bool HandleWindowResized(Mathematics::Vector2<int> newWindowSize);

	public:
		Engine(Renderer* renderer, Window* window);
		~Engine();

		void Init();
	};
}