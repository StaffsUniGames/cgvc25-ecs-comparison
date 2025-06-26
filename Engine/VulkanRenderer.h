#pragma once
#define VULKAN_HPP_NO_EXCEPTIONS
#include "vulkan/vulkan.hpp"
#include "Mathematics.h"
#include "Renderer.h"
#include "Shaders.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <deque>
#include <functional>
#include <glm/glm.hpp>
#include <stddef.h>

namespace Weave
{
	namespace Graphics
	{
		class IVulkanSurface
		{
		public:
			virtual vk::SurfaceKHR GetVulkanSurface(vk::Instance instance) = 0;
			virtual std::vector<const char*> GetVulkanExtensions() = 0;
			virtual Mathematics::Vector2<int> GetSurfaceSize() = 0;
		};

		class VulkanRenderer : public Renderer
		{
		private:
			vk::DispatchLoaderDynamic m_dispatchLoader;

			vk::Instance m_instance;
			vk::Instance CreateInstance(IVulkanSurface* targetWindowInterface);

			std::vector<const char*> GetRequestedExtensions(IVulkanSurface* targetWindowInterface);
			std::vector<const char*> GetRequestedLayers();

			bool CheckExtensionSupport(std::vector<const char*> requestedExtensions, std::vector<vk::ExtensionProperties> supportedExtensions);
			bool CheckLayerSupport(std::vector<const char*> requestedLayers, std::vector<vk::LayerProperties> supportedLayers);

			vk::PhysicalDevice m_physicalDevice;
			vk::PhysicalDevice SelectPhysicalDevice(vk::Instance instance);
			static bool ComparePhysicalDevices(vk::PhysicalDevice& deviceA, vk::PhysicalDevice& deviceB);
			static uint16_t AssessDeviceType(vk::PhysicalDeviceType deviceType);

			vk::Device m_logicalDevice;
			vk::Device CreateLogicalDevice(vk::PhysicalDevice physicalDevice, vk::SurfaceKHR surface);
			uint32_t FindQueueFamilyIndex(vk::PhysicalDevice physicalDevice, vk::SurfaceKHR surface, vk::QueueFlags queueType);

			vk::Queue m_graphicsQueue;
			uint32_t m_graphicsQueueFamilyIndex;

			vk::SurfaceKHR m_targetSurface;
			vk::SurfaceKHR CreateSurface(vk::Instance instance, IVulkanSurface* targetWindowInterface);

			struct SwapchainInfo
			{
			public:
				void ClearSwapchain();

				std::deque<std::function<void()>> deletionQueue;

				vk::SwapchainKHR swapchain;
				vk::Extent2D extent;
				vk::PresentModeKHR presentMode;
				vk::SurfaceFormatKHR surfaceFormat;

				std::vector<vk::Image> images;
				std::vector<vk::ImageView> imageViews;

				bool outdated = false;
			};

			SwapchainInfo m_swapchainInfo;
			SwapchainInfo CreateSwapchain(vk::Device logicalDevice, vk::PhysicalDevice physicalDevice, vk::SurfaceKHR surface, IVulkanSurface* targetWindowInterface);
			vk::Extent2D ChooseExtent(uint32_t targetWidth, uint32_t targetHeight, vk::SurfaceCapabilitiesKHR surfaceCapabilities);
			vk::PresentModeKHR ChoosePresentMode(std::vector <vk::PresentModeKHR> presentModeOptions);
			static uint16_t AssessPresentMode(vk::PresentModeKHR presentMode);
			vk::SurfaceFormatKHR ChooseSurfaceFormat(std::vector<vk::SurfaceFormatKHR> surfaceFormatOptions);
			vk::ImageView CreateImageView(vk::Device logicalDevice, vk::Image image, vk::Format format);

			vk::Semaphore CreateSemaphore(vk::Device& logicalDevice);
			vk::Fence CreateFence(vk::Device& logicalDevice);

			struct Frame
			{
			public:
				vk::CommandBuffer commandBuffer;
				vk::Semaphore semaphoreAquireImage;
				vk::Semaphore semaphoreRenderFinished;
				vk::Fence fenceRenderFinished;

				void RecordCommandBuffer(uint32_t imageIndex,
					vk::Buffer vertexBuffer,
					vk::DeviceSize vertexBufferOffset,
					vk::Buffer indexBuffer,
					vk::DeviceSize indexBufferOffset,
					vk::PipelineLayout m_pipelineLayout,
					vk::DescriptorSet descriptorSet,
					uint32_t indexCount,
					std::vector<vk::ShaderEXT>& shaders,
					VulkanRenderer::SwapchainInfo swapchainInfo,
					vk::DispatchLoaderDynamic dispatchLoader);
				void TransitionImageLayout(vk::CommandBuffer commandBuffer, vk::Image image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout, vk::AccessFlags srcAccessMask, vk::AccessFlags dstAccessMask, vk::PipelineStageFlags srcStage, vk::PipelineStageFlags dstStage);
			};

			std::vector<Frame> m_frames;
			uint32_t frameIndex = 0;
			Frame CreateFrame(vk::CommandBuffer commandBuffer);

			vk::ShaderEXT CreateShaderObject(vk::Device logicalDevice, const char* shaderFilename, std::vector<vk::DescriptorSetLayout> setLayouts, ShaderType shaderType, vk::DispatchLoaderDynamic dispatchLoader);
			std::vector<vk::ShaderEXT> m_shaders;

			vk::CommandPool m_commandPool;
			vk::CommandPool CreateCommandPool(vk::Device logicalDevice, uint32_t queueFamilyIndex);
			vk::CommandBuffer AllocateCommandBuffer(vk::Device logicalDevice, vk::CommandPool commandPool);

			struct Vertex
			{
			public:
				glm::vec2 position;
				glm::vec2 texCoord;

				static vk::VertexInputBindingDescription2EXT GetBindingDescription();
				static std::array<vk::VertexInputAttributeDescription2EXT, 2> GetAttributeDescriptions();
			};

			struct BufferInfo
			{
			public:
				vk::Buffer buffer;
				vk::DeviceMemory memory;
				void* mappedMemory; // Set to nullptr if unused
			};

			BufferInfo m_vertexBufferInfo;
			BufferInfo CreateVertexBuffer(std::vector<Vertex> vertices, vk::Device logicalDevice, vk::PhysicalDevice physicalDevice);
			BufferInfo m_indexBufferInfo;
			BufferInfo CreateIndexBuffer(std::vector<uint16_t> indices, vk::Device logicalDevice, vk::PhysicalDevice physicalDevice);
			BufferInfo CreateBuffer(std::size_t size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties, vk::Device logicalDevice, vk::PhysicalDevice physicalDevice);

			struct GridInfo
			{
				int gridWidth;
				int gridHeight;
			};

			BufferInfo m_gridInfoBuffer;
			BufferInfo m_bitsetBuffer;
			vk::DescriptorSetLayout CreateDescriptorSetLayout(vk::Device logicalDevice);
			vk::DescriptorPool CreateDescriptorPool(vk::Device logicalDevice);
			vk::DescriptorSet m_descriptorSet;
			vk::DescriptorSet CreateDescriptorSet(vk::Device logicalDevice, vk::DescriptorPool descriptorPool, vk::DescriptorSetLayout descriptorSetLayout);
			void UpdateDescriptorSet(vk::Device logicalDevice, vk::DescriptorSet descriptorSet, vk::Buffer bitsetBuffer, vk::Buffer gridInfoBuffer);

			uint32_t FindMemoryType(vk::PhysicalDevice device, uint32_t typeFilter, vk::MemoryPropertyFlags properties);

			vk::PipelineLayout m_pipelineLayout;
			vk::PipelineLayout CreatePipelineLayout(vk::Device logicalDevice, std::vector<vk::DescriptorSetLayout> descriptorSetLayouts);

			std::vector<Vertex> m_vertices = {
				{{-1.0f, -1.0f}, {0.0f, 0.0f}}, // Bottom-left
				{{1.0f, -1.0f}, {1.0f, 0.0f}},  // Bottom-right
				{{1.0f, 1.0f}, {1.0f, 1.0f}},   // Top-right
				{{-1.0f, 1.0f}, {0.0f, 1.0f}},  // Top-left
			};

			std::vector<uint16_t> m_indices = {
				0, 1, 2, 2, 3, 0 // Two triangles for the quad
			};

			IVulkanSurface* m_targetWindow;

#if defined ENABLE_VULKAN_VALIDATION_LAYER
			void BindDebugMessenger(vk::Instance instance, vk::DispatchLoaderDynamic dispatchLoader);
			static VKAPI_ATTR VkBool32 VKAPI_CALL OnValidationCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData);
#endif

			std::deque<std::function<void()>> deletionQueue;

			void HandleSurfaceResized(Mathematics::Vector2<int> newWindowSize) override;

			template<typename T>
			T VkCheck(vk::ResultValue<T> checkTarget, const char* errorMessageOverride = "Error: Fatal Vulkan failure.")
			{
				if (checkTarget.result != vk::Result::eSuccess)
				{
					throw std::runtime_error(errorMessageOverride);
				}

				return checkTarget.value;
			}

		public:
			VulkanRenderer();
			~VulkanRenderer();

			void Draw(std::vector<uint32_t> bitset) override;
			void Init(Window& targetWindow, Mathematics::Vector2<uint16_t> gridSize) override;
		};
	}
}