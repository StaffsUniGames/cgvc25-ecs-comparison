#pragma once
#include "Window.h"
#include "Mathematics.h"

namespace Weave
{
	class Renderer
	{
	public:
		Renderer() { };

		virtual void Init(Window& targetWindow, Mathematics::Vector2<uint16_t> gridSize) = 0;
		virtual void Draw(std::vector<uint32_t> bitset) = 0;

		virtual void HandleSurfaceResized(Mathematics::Vector2<int> newWindowSize) = 0;
	};
}