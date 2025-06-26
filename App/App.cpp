#pragma once
#include "AppWindow.h"
#include "ResourceManager.h"
#include "Engine.h"
#include <iostream>
#include <chrono>

using namespace Weave;

int main()
{
	AppWindow* window = new AppWindow();
	Graphics::VulkanRenderer* renderer = new Graphics::VulkanRenderer();

	Engine* engine = new Engine(renderer, window);

	engine->Init();

	delete engine;

	delete renderer;
	window->Cleanup();
	delete window;

	return 0;
}