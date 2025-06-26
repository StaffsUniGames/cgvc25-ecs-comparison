#pragma once
#define GLFW_INCLUDE_VULKAN
#include "GLFW/glfw3.h"
#include "Window.h"
#include "VulkanRenderer.h"
#include <iostream>

namespace Weave
{
	class AppWindow : public Window, public Graphics::IVulkanSurface
	{
	private:
		GLFWwindow* window;

	public:
		AppWindow();
		~AppWindow();

		void Init(Mathematics::Vector2<uint16_t> targetSize) override;
		void Cleanup() override;
		void Update() override;
		void SetTitle(const char* newTitle) override;
		void SetContextThread() override;

		std::vector<const char*> GetVulkanExtensions() override;
		vk::SurfaceKHR GetVulkanSurface(vk::Instance instance) override;
		Mathematics::Vector2<int> GetSurfaceSize() override;

		static void HandleWindowError(int error, const char* description);
		static void HandleKeyInput(GLFWwindow* window, int key, int scancode, int action, int mods);
		static void HandleWindowClosed(GLFWwindow* window);
		static void HandleWindowMinimised(GLFWwindow* window, int iconified);
		static void HandleWindowResized(GLFWwindow* window, int width, int height);
	};
}