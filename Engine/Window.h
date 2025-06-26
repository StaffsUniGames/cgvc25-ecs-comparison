#pragma once
#include "Events.h"
#include "Mathematics.h"

namespace Weave
{
	class Window
	{
	protected:
		static Window* instance;

	public:
		Window() { delete instance;  instance = this; };
		~Window() { instance = nullptr; };

		virtual void Init(Mathematics::Vector2<uint16_t> targetSize) = 0;
		virtual void Cleanup() = 0;
		virtual void Update() = 0;
		virtual void SetTitle(const char* newTitle) = 0;
		virtual void SetContextThread() = 0;

		Utilities::Event<bool> OnWindowClosed;
		Utilities::Event<bool, bool> OnWindowMinimised;
		Utilities::Event<bool, Mathematics::Vector2<int>> OnWindowResized;
	};
}