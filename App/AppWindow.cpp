#pragma once
#include "AppWindow.h"

namespace Weave
{
	AppWindow::AppWindow()
	{
		window = NULL;
	}

	AppWindow::~AppWindow() { }

	void AppWindow::Init(Mathematics::Vector2<uint16_t> targetSize)
	{
		if (!glfwInit())
		{
			throw std::exception("Failed to initialise GLFW.");
		}

		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

		glfwSetErrorCallback(HandleWindowError);

		window = glfwCreateWindow(targetSize.x, targetSize.y, "My Title", NULL, NULL);

		if (!window)
		{
			throw std::exception("Failed to initialise GLFW window.");
		}

		glfwSetKeyCallback(window, HandleKeyInput);
		glfwSetWindowCloseCallback(window, HandleWindowClosed);
		glfwSetWindowIconifyCallback(window, HandleWindowMinimised);
		glfwSetFramebufferSizeCallback(window, HandleWindowResized);
	}

	void AppWindow::Update()
	{
		if (!glfwWindowShouldClose(window))
		{
			glfwPollEvents();
		}
	}

	void AppWindow::SetTitle(const char* newTitle)
	{
		glfwSetWindowTitle(window, newTitle);
	}

	void AppWindow::SetContextThread()
	{
		glfwMakeContextCurrent(window);
	}

	void AppWindow::Cleanup()
	{
		glfwDestroyWindow(window);
		glfwTerminate();
	}

	std::vector<const char*> AppWindow::GetVulkanExtensions()
	{
		uint32_t extensionCount;
		const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&extensionCount);

		return std::vector<const char*>(glfwExtensions, glfwExtensions + extensionCount);
	}

	vk::SurfaceKHR AppWindow::GetVulkanSurface(vk::Instance vkInstance)
	{
		VkSurfaceKHR surface;
		VkResult surfaceResult = glfwCreateWindowSurface(vkInstance, window, NULL, &surface);

		if (surfaceResult != VK_SUCCESS)
			throw std::exception("Could not generate Vulkan surface.");

		return surface;
	}

	Mathematics::Vector2<int> AppWindow::GetSurfaceSize()
	{
		Mathematics::Vector2<int> returnVector;

		glfwGetFramebufferSize(window, &returnVector.x, &returnVector.y);
		return returnVector;
	}

	void AppWindow::HandleWindowError(int error, const char* description)
	{
		std::cout << "Error code: " << error << "\n" << description;
	}

	void AppWindow::HandleKeyInput(GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
			glfwSetWindowShouldClose(window, GLFW_TRUE);
	}

	void AppWindow::HandleWindowClosed(GLFWwindow* window)
	{
		Window::instance->OnWindowClosed();
	}

	void AppWindow::HandleWindowMinimised(GLFWwindow* window, int iconified)
	{
		Window::instance->OnWindowMinimised(iconified);
	}

	void AppWindow::HandleWindowResized(GLFWwindow* window, int width, int height)
	{
		Window::instance->OnWindowResized(Mathematics::Vector2<int>(width, height));
	}
}