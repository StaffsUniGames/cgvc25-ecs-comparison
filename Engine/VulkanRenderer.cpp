#include "VulkanRenderer.h"
#include "VulkanRenderer.h"
#include "VulkanRenderer.h"
#include "VulkanRenderer.h"
#include "VulkanRenderer.h"
#include "VulkanRenderer.h"
#include "VulkanRenderer.h"
#pragma once
#include "VulkanRenderer.h"
#include "Mathematics.h"

namespace Weave
{
	namespace Graphics
	{
		vk::Instance VulkanRenderer::CreateInstance(IVulkanSurface* targetWindowInterface)
		{
			uint32_t vulkanVersion = VkCheck(vk::enumerateInstanceVersion(), "Failed to get Vulkan API version, ensure Vulkan is installed on this device.");

			vk::ApplicationInfo vulkanAppInfo = vk::ApplicationInfo(
				"Weave App", // Application Name
				NULL, // Application Version
				"Weave Engine", // Engine Name
				NULL, // Engine Version
				vulkanVersion // Vulkan API Version
			);

			std::vector<const char*> requestedExtensions = GetRequestedExtensions(targetWindowInterface);
			std::vector<const char*> requestedLayers = GetRequestedLayers();

			if (!CheckExtensionSupport(requestedExtensions, vk::enumerateInstanceExtensionProperties().value) || !CheckLayerSupport(requestedLayers, vk::enumerateInstanceLayerProperties().value))
			{
				std::cerr << "Missing Vulkan support for required Extensions or Layers";
				return nullptr;
			}

			vk::InstanceCreateInfo vulkanInstanceInfo = vk::InstanceCreateInfo(
				vk::InstanceCreateFlags(), // Instance Creation Flags
				&vulkanAppInfo, // App Information
				(uint32_t)requestedLayers.size(), // Enabled Layer Count
				requestedLayers.data(), // Enabled Layer Names
				(uint32_t)requestedExtensions.size(), // Extension Count
				requestedExtensions.data() // Extension Names
			);

			vk::Instance instance = VkCheck(vk::createInstance(vulkanInstanceInfo), "Failed to create Vulkan instance.");

			deletionQueue.push_back([this, instance]() {
				instance.destroy();
				});

			return instance;
		}

		std::vector<const char*> VulkanRenderer::GetRequestedExtensions(IVulkanSurface* targetWindowInterface)
		{
			std::vector<const char*> requestedExtensions;

			requestedExtensions = targetWindowInterface->GetVulkanExtensions();

#if defined ENABLE_VULKAN_VALIDATION_LAYER
			requestedExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif

			return requestedExtensions;
		}

		std::vector<const char*> VulkanRenderer::GetRequestedLayers()
		{
			std::vector<const char*> requestedLayers;

#if defined ENABLE_VULKAN_VALIDATION_LAYER
			requestedLayers.push_back("VK_LAYER_KHRONOS_validation");
#endif

			return requestedLayers;
		}

		bool VulkanRenderer::CheckExtensionSupport(std::vector<const char*> requestedExtensions, std::vector<vk::ExtensionProperties> supportedExtensions)
		{
			std::vector<const char*> missingExtensions;
			for (const char* requestedExtension : requestedExtensions)
			{
				bool extensionFound = false;
				for (vk::ExtensionProperties supportedExtension : supportedExtensions)
				{
					if (strcmp(supportedExtension.extensionName, requestedExtension) == 0)
					{
						extensionFound = true;
						break;
					}
				}

				if (!extensionFound)
					missingExtensions.push_back(requestedExtension);
			}

			return missingExtensions.size() == 0;
		}

		bool VulkanRenderer::CheckLayerSupport(std::vector<const char*> requestedLayers, std::vector<vk::LayerProperties> supportedLayers)
		{
			std::vector<const char*>  missingLayers;
			for (const char* requestedLayer : requestedLayers)
			{
				bool layerFound = false;
				for (vk::LayerProperties supportedLayer : supportedLayers)
				{
					if (strcmp(supportedLayer.layerName, requestedLayer) == 0)
					{
						layerFound = true;
						break;
					}
				}

				if (!layerFound)
					missingLayers.push_back(requestedLayer);
			}

			return missingLayers.size() == 0;
		}

		vk::PhysicalDevice VulkanRenderer::SelectPhysicalDevice(vk::Instance instance)
		{
			std::vector<vk::PhysicalDevice> avaliableDevices = VkCheck(instance.enumeratePhysicalDevices(), "Error: Could not find valid GPU.");

			std::vector<const char*> requestedExtensions;
			requestedExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

			std::sort(avaliableDevices.begin(), avaliableDevices.end(), &ComparePhysicalDevices);

			for (vk::PhysicalDevice device : avaliableDevices)
			{
				if (CheckExtensionSupport(requestedExtensions, device.enumerateDeviceExtensionProperties().value))
					return device;
			}

			return nullptr;
		}

		bool VulkanRenderer::ComparePhysicalDevices(vk::PhysicalDevice& deviceA, vk::PhysicalDevice& deviceB)
		{
			vk::PhysicalDeviceProperties propertiesA = deviceA.getProperties();
			vk::PhysicalDeviceProperties propertiesB = deviceB.getProperties();

			uint16_t typeA_Assessment = AssessDeviceType(propertiesA.deviceType);
			uint16_t typeB_Assessment = AssessDeviceType(propertiesB.deviceType);

			if (typeA_Assessment != typeB_Assessment)
				return typeA_Assessment > typeB_Assessment;

			vk::PhysicalDeviceMemoryProperties memoryA = deviceA.getMemoryProperties();
			vk::PhysicalDeviceMemoryProperties memoryB = deviceB.getMemoryProperties();

			return memoryA.memoryHeapCount >= memoryB.memoryHeapCount;
		}

		uint16_t VulkanRenderer::AssessDeviceType(vk::PhysicalDeviceType deviceType)
		{
			switch (deviceType)
			{
			case vk::PhysicalDeviceType::eCpu:
				return 0;
			case vk::PhysicalDeviceType::eIntegratedGpu:
				return 1;
			case vk::PhysicalDeviceType::eDiscreteGpu:
				return 2;
			}

			return 0;
		}

		vk::Device VulkanRenderer::CreateLogicalDevice(vk::PhysicalDevice physicalDevice, vk::SurfaceKHR surface)
		{
			uint32_t graphicsIndex = FindQueueFamilyIndex(physicalDevice, surface, vk::QueueFlagBits::eGraphics);
			float queuePriority = 1.0f;

			vk::DeviceQueueCreateInfo queueInfo = vk::DeviceQueueCreateInfo(
				vk::DeviceQueueCreateFlags(),
				graphicsIndex,
				1,
				&queuePriority
			);

			vk::PhysicalDeviceSynchronization2FeaturesKHR syncFeatures = vk::PhysicalDeviceSynchronization2FeaturesKHR(true);
			vk::PhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeatures = vk::PhysicalDeviceDynamicRenderingFeatures(true, &syncFeatures);
			vk::PhysicalDeviceShaderObjectFeaturesEXT shaderFeatures = vk::PhysicalDeviceShaderObjectFeaturesEXT(true, &dynamicRenderingFeatures);
			vk::PhysicalDeviceFeatures deviceFeatures = vk::PhysicalDeviceFeatures();

			std::vector<const char*> requestedLayers = GetRequestedLayers();
			std::vector<const char*> requestedExtensions = std::vector<const char*>{ VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_EXT_SHADER_OBJECT_EXTENSION_NAME, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME };

			vk::DeviceCreateInfo deviceInfo = vk::DeviceCreateInfo(
				vk::DeviceCreateFlags(),
				1, // Queue count
				&queueInfo,
				(uint32_t)requestedLayers.size(),
				requestedLayers.data(),
				(uint32_t)requestedExtensions.size(),
				requestedExtensions.data(),
				&deviceFeatures,
				&shaderFeatures
			);

			vk::ResultValue<vk::Device> createdLogicalDevice = physicalDevice.createDevice(deviceInfo);

			if (createdLogicalDevice.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to create a logical device.";
				return nullptr;
			}

			deletionQueue.push_back([this, createdLogicalDevice]() {
				createdLogicalDevice.value.destroy();
				});

			return createdLogicalDevice.value;
		}

		uint32_t VulkanRenderer::FindQueueFamilyIndex(vk::PhysicalDevice physicalDevice, vk::SurfaceKHR surface, vk::QueueFlags queueType)
		{
			std::vector<vk::QueueFamilyProperties> queueFamilies = physicalDevice.getQueueFamilyProperties();

			for (int i = 0; i < queueFamilies.size(); ++i)
			{
				if (queueFamilies[i].queueFlags & queueType && (!surface || physicalDevice.getSurfaceSupportKHR(i, surface).result == vk::Result::eSuccess))
					return i;
			}

			return UINT32_MAX;
		}

		vk::SurfaceKHR VulkanRenderer::CreateSurface(vk::Instance instance, IVulkanSurface *targetWindowInterface)
		{
			vk::SurfaceKHR createdSurface = targetWindowInterface->GetVulkanSurface(instance);

			deletionQueue.push_back([this, instance, createdSurface]() {
				instance.destroySurfaceKHR(createdSurface);
				});

			return createdSurface;
		}

		void VulkanRenderer::SwapchainInfo::ClearSwapchain()
		{
			while (!deletionQueue.empty())
			{
				deletionQueue.back()();
				deletionQueue.pop_back();
			}

			images.clear();
			imageViews.clear();
		}

		VulkanRenderer::SwapchainInfo VulkanRenderer::CreateSwapchain(vk::Device logicalDevice, vk::PhysicalDevice physicalDevice, vk::SurfaceKHR surface, IVulkanSurface* targetWindowInterface)
		{
			VulkanRenderer::SwapchainInfo returnInfo;
			returnInfo.outdated = false;

			vk::SurfaceCapabilitiesKHR surfaceCapabilities = physicalDevice.getSurfaceCapabilitiesKHR(surface).value;
			returnInfo.surfaceFormat = ChooseSurfaceFormat(physicalDevice.getSurfaceFormatsKHR(surface).value);
			returnInfo.presentMode = ChoosePresentMode(physicalDevice.getSurfacePresentModesKHR(surface).value);

			Mathematics::Vector2<int> surfaceSize = targetWindowInterface->GetSurfaceSize();
			returnInfo.extent = ChooseExtent(surfaceSize.x, surfaceSize.y, surfaceCapabilities);

			vk::SwapchainCreateInfoKHR swapchainInfo = vk::SwapchainCreateInfoKHR(
				vk::SwapchainCreateFlagsKHR(),
				surface,
				std::min(surfaceCapabilities.maxImageCount, surfaceCapabilities.minImageCount + 1),
				returnInfo.surfaceFormat.format,
				returnInfo.surfaceFormat.colorSpace,
				returnInfo.extent,
				1,
				vk::ImageUsageFlagBits::eColorAttachment
			);

			swapchainInfo.preTransform = surfaceCapabilities.currentTransform;
			swapchainInfo.presentMode = returnInfo.presentMode;
			swapchainInfo.clipped = VK_TRUE;

			swapchainInfo.oldSwapchain = vk::SwapchainKHR(nullptr);

			vk::ResultValue<vk::SwapchainKHR> swapchainCreationResult = logicalDevice.createSwapchainKHR(swapchainInfo);

			if (swapchainCreationResult.result == vk::Result::eSuccess)
			{
				returnInfo.swapchain = swapchainCreationResult.value;

				returnInfo.deletionQueue.push_back([this, logicalDevice, returnInfo]() {
					logicalDevice.destroySwapchainKHR(returnInfo.swapchain);
					});
			}
			else
			{
				std::cerr << "Error: Failed to create swapchain.";
				return VulkanRenderer::SwapchainInfo { };
			}

			returnInfo.images = logicalDevice.getSwapchainImagesKHR(returnInfo.swapchain).value;

			for (uint32_t i = 0; i < returnInfo.images.size(); ++i)
			{
				vk::ImageView imageView = CreateImageView(logicalDevice, returnInfo.images[i], returnInfo.surfaceFormat.format);
				returnInfo.imageViews.push_back(imageView);
				VkImageView imageViewHandle = imageView;
				returnInfo.deletionQueue.push_back([imageViewHandle, logicalDevice]() {
					vkDestroyImageView(logicalDevice, imageViewHandle, nullptr);
					});
			}

			return returnInfo;
		}

		vk::Extent2D VulkanRenderer::ChooseExtent(uint32_t targetWidth, uint32_t targetHeight, vk::SurfaceCapabilitiesKHR surfaceCapabilities)
		{
			if (surfaceCapabilities.currentExtent.width != UINT32_MAX)
				return surfaceCapabilities.currentExtent;

			return vk::Extent2D(Mathematics::Clamp(targetWidth, surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width), Mathematics::Clamp(targetHeight, surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height));
		}

		vk::PresentModeKHR VulkanRenderer::ChoosePresentMode(std::vector<vk::PresentModeKHR> presentModeOptions)
		{
			vk::PresentModeKHR preferredPresentMode = presentModeOptions[0];
			uint16_t preferredPresentModeAssessment = AssessPresentMode(preferredPresentMode);

			for (vk::PresentModeKHR presentMode : presentModeOptions)
			{
				uint16_t presentModeAssessment = AssessPresentMode(presentMode);
				if (presentModeAssessment <= preferredPresentModeAssessment)
					continue;

				preferredPresentMode = presentMode;
				preferredPresentModeAssessment = presentModeAssessment;

			}
			return preferredPresentMode;
		}

		uint16_t VulkanRenderer::AssessPresentMode(vk::PresentModeKHR presentMode)
		{
			switch (presentMode)
			{
			case vk::PresentModeKHR::eImmediate:
				return 0;
			case vk::PresentModeKHR::eFifo:
				return 1;
			case vk::PresentModeKHR::eFifoRelaxed:
				return 2;
			case vk::PresentModeKHR::eMailbox:
				return 3;
			}

			return 0;
		}

		vk::SurfaceFormatKHR VulkanRenderer::ChooseSurfaceFormat(std::vector<vk::SurfaceFormatKHR> surfaceFormatOptions)
		{
			const vk::SurfaceFormatKHR preferredFormats[5] = {
				vk::Format::eR8G8B8A8Unorm,
				vk::Format::eB8G8R8A8Unorm,
				vk::Format::eA2B10G10R10UnormPack32,
				vk::Format::eA2R10G10B10UnormPack32,
				vk::Format::eR16G16B16A16Sfloat
			};

			vk::SurfaceFormatKHR bestFormatFound = surfaceFormatOptions[0];
			uint16_t bestFormatFoundIndex = UINT16_MAX;

			for (vk::SurfaceFormatKHR surfaceFormat : surfaceFormatOptions)
			{
				const vk::SurfaceFormatKHR* preferredCheckResult = std::find(std::begin(preferredFormats), std::end(preferredFormats), surfaceFormat);

				if (preferredCheckResult == std::end(preferredFormats))
					continue;

				uint16_t newFormatIndex = (uint16_t)std::distance(preferredFormats, preferredCheckResult);

				if (newFormatIndex >= bestFormatFoundIndex)
					continue;

				bestFormatFound = surfaceFormat;
				bestFormatFoundIndex = newFormatIndex;

				if (newFormatIndex == 0)
					break;
			}

			if (bestFormatFoundIndex == UINT16_MAX)
				std::cerr << "Preferred Vulkan surface format not found, resorting to surface default.";

			return bestFormatFound;
		}

		vk::ImageView VulkanRenderer::CreateImageView(vk::Device logicalDevice, vk::Image image, vk::Format format)
		{
			vk::ImageViewCreateInfo imageViewInfo = vk::ImageViewCreateInfo(
				vk::ImageViewCreateFlags(),
				image,
				vk::ImageViewType::e2D,
				format,
				vk::ComponentMapping(vk::ComponentSwizzle::eIdentity, vk::ComponentSwizzle::eIdentity, vk::ComponentSwizzle::eIdentity, vk::ComponentSwizzle::eIdentity),
				vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1)
			);

			vk::ResultValue<vk::ImageView> createdImageView = logicalDevice.createImageView(imageViewInfo);

			if (createdImageView.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Unable to create Vulkan Image View.";
				return nullptr;
			}

			deletionQueue.push_back([this, logicalDevice, createdImageView]() {
				logicalDevice.destroyImageView(createdImageView.value);
				});

			return createdImageView.value;
		}

		vk::Semaphore VulkanRenderer::CreateSemaphore(vk::Device& logicalDevice)
		{
			vk::SemaphoreCreateInfo semaphoreInfo;

			vk::Semaphore semaphore = logicalDevice.createSemaphore(semaphoreInfo).value;
			VkSemaphore handle = semaphore;

			deletionQueue.push_back([handle, logicalDevice]() {
				vkDestroySemaphore(logicalDevice, handle, nullptr);
				});

			return semaphore;
		}

		vk::Fence VulkanRenderer::CreateFence(vk::Device& logicalDevice)
		{
			vk::FenceCreateInfo fenceInfo;
			fenceInfo.setFlags(vk::FenceCreateFlagBits::eSignaled);

			vk::Fence fence = logicalDevice.createFence(fenceInfo).value;
			VkFence handle = fence;

			deletionQueue.push_back([handle, logicalDevice]() {
				vkDestroyFence(logicalDevice, handle, nullptr);
				});

			return fence;
		}

		VulkanRenderer::Frame VulkanRenderer::CreateFrame(vk::CommandBuffer commandBuffer)
		{
			Frame frame{};

			frame.commandBuffer = commandBuffer;

			frame.semaphoreAquireImage = CreateSemaphore(m_logicalDevice);
			frame.semaphoreRenderFinished = CreateSemaphore(m_logicalDevice);
			frame.fenceRenderFinished = CreateFence(m_logicalDevice);

			return frame;
		}

		void VulkanRenderer::Frame::RecordCommandBuffer(
			uint32_t imageIndex,
			vk::Buffer vertexBuffer,
			vk::DeviceSize vertexBufferOffset,
			vk::Buffer indexBuffer,
			vk::DeviceSize indexBufferOffset,
			vk::PipelineLayout pipelineLayout,
			vk::DescriptorSet descriptorSet,
			uint32_t indexCount,
			std::vector<vk::ShaderEXT>& shaders,
			VulkanRenderer::SwapchainInfo swapchainInfo,
			vk::DispatchLoaderDynamic dispatchLoader)
		{
			vk::RenderingAttachmentInfoKHR colorAttachment{};
			colorAttachment.imageView = swapchainInfo.imageViews[imageIndex];
			colorAttachment.imageLayout = vk::ImageLayout::eAttachmentOptimal;
			colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
			colorAttachment.storeOp = vk::AttachmentStoreOp::eStore;
			colorAttachment.clearValue = vk::ClearValue({ 0.0f, 0.0f, 0.0f, 1.0f });

			vk::RenderingInfoKHR renderingInfo{};
			renderingInfo.renderArea = vk::Rect2D({ 0, 0 }, swapchainInfo.extent);
			renderingInfo.layerCount = 1;
			renderingInfo.colorAttachmentCount = 1;
			renderingInfo.pColorAttachments = &colorAttachment;

			vk::CommandBufferBeginInfo beginInfo = {};
			commandBuffer.begin(beginInfo);

			TransitionImageLayout(commandBuffer, swapchainInfo.images[imageIndex], vk::ImageLayout::eUndefined, vk::ImageLayout::eAttachmentOptimal, vk::AccessFlagBits::eNone, vk::AccessFlagBits::eColorAttachmentWrite, vk::PipelineStageFlagBits::eTopOfPipe, vk::PipelineStageFlagBits::eColorAttachmentOutput);

			vk::Viewport viewport = vk::Viewport(0.0f, 0.0f, swapchainInfo.extent.width, swapchainInfo.extent.height, 0.0f, 1.0f);
			commandBuffer.setViewportWithCount(viewport, dispatchLoader);

			vk::Rect2D scissor = vk::Rect2D({ 0,0 }, { swapchainInfo.extent });
			commandBuffer.setScissorWithCount(scissor, dispatchLoader);

			commandBuffer.setRasterizerDiscardEnable(0, dispatchLoader);
			commandBuffer.setPolygonModeEXT(vk::PolygonMode::eFill, dispatchLoader);
			commandBuffer.setRasterizationSamplesEXT(vk::SampleCountFlagBits::e1, dispatchLoader);
			uint32_t sampleMask = 1;
			commandBuffer.setSampleMaskEXT(vk::SampleCountFlagBits::e1, sampleMask, dispatchLoader);
			commandBuffer.setAlphaToCoverageEnableEXT(0, dispatchLoader);
			commandBuffer.setCullMode(vk::CullModeFlagBits::eNone, dispatchLoader);
			commandBuffer.setDepthTestEnable(0, dispatchLoader);
			commandBuffer.setDepthWriteEnable(0, dispatchLoader);
			commandBuffer.setDepthBiasEnable(0, dispatchLoader);
			commandBuffer.setStencilTestEnable(0, dispatchLoader);
			commandBuffer.setPrimitiveTopology(vk::PrimitiveTopology::eTriangleList, dispatchLoader);
			commandBuffer.setPrimitiveRestartEnable(0, dispatchLoader);
			uint32_t colorBlendEnable = 0;
			commandBuffer.setColorBlendEnableEXT(0, colorBlendEnable, dispatchLoader);
			vk::ColorBlendEquationEXT equation;
			equation.colorBlendOp = vk::BlendOp::eAdd;
			equation.dstColorBlendFactor = vk::BlendFactor::eZero;
			equation.srcColorBlendFactor = vk::BlendFactor::eOne;
			commandBuffer.setColorBlendEquationEXT(0, equation, dispatchLoader);
			vk::ColorComponentFlags colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
			commandBuffer.setColorWriteMaskEXT(0, colorWriteMask, dispatchLoader);

			commandBuffer.beginRenderingKHR(renderingInfo, dispatchLoader);

			commandBuffer.setVertexInputEXT(Vertex::GetBindingDescription(), Vertex::GetAttributeDescriptions(), dispatchLoader);

			commandBuffer.bindVertexBuffers(0, vertexBuffer, { vertexBufferOffset });
			commandBuffer.bindIndexBuffer(indexBuffer, indexBufferOffset, vk::IndexType::eUint16);
			commandBuffer.bindShadersEXT({ vk::ShaderStageFlagBits::eVertex, vk::ShaderStageFlagBits::eFragment }, shaders, dispatchLoader);
			commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipelineLayout, 0, 1, &descriptorSet, 0, nullptr);

			commandBuffer.drawIndexed(indexCount, 1, 0, 0, 0);

			commandBuffer.endRenderingKHR(dispatchLoader);

			TransitionImageLayout(commandBuffer, swapchainInfo.images[imageIndex], vk::ImageLayout::eAttachmentOptimal, vk::ImageLayout::ePresentSrcKHR, vk::AccessFlagBits::eColorAttachmentWrite, vk::AccessFlagBits::eNone, vk::PipelineStageFlagBits::eColorAttachmentOutput, vk::PipelineStageFlagBits::eBottomOfPipe);

			commandBuffer.end();
		}


		void VulkanRenderer::Frame::TransitionImageLayout(vk::CommandBuffer commandBuffer, vk::Image image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout, vk::AccessFlags srcAccessMask, vk::AccessFlags dstAccessMask, vk::PipelineStageFlags srcStage, vk::PipelineStageFlags dstStage)
		{
			vk::ImageSubresourceRange access;
			access.aspectMask = vk::ImageAspectFlagBits::eColor;
			access.baseMipLevel = 0;
			access.levelCount = 1;
			access.baseArrayLayer = 0;
			access.layerCount = 1;

			vk::ImageMemoryBarrier barrier;
			barrier.oldLayout = oldLayout;
			barrier.newLayout = newLayout;
			barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.image = image;
			barrier.subresourceRange = access;

			vk::PipelineStageFlags sourceStage, destinationStage;

			barrier.srcAccessMask = srcAccessMask;
			barrier.dstAccessMask = dstAccessMask;

			commandBuffer.pipelineBarrier(
				srcStage, dstStage, vk::DependencyFlags(), nullptr, nullptr, barrier);
		}

		vk::ShaderEXT VulkanRenderer::CreateShaderObject(vk::Device logicalDevice, const char* shaderFilename, std::vector<vk::DescriptorSetLayout> setLayouts, ShaderType shaderType, vk::DispatchLoaderDynamic dispatchLoader)
		{
			std::ifstream shaderFile(shaderFilename, std::ios::binary);

			if (!shaderFile.good())
			{
				std::cerr << "Error: Could not access shader file: " << shaderFilename << "\n";
				return nullptr;
			}

			std::string shaderCode((std::istreambuf_iterator<char>(shaderFile)), std::istreambuf_iterator<char>());
			shaderFile.close();

			vk::ShaderCreateInfoEXT shaderInfo = {};
			shaderInfo.setFlags(vk::ShaderCreateFlagBitsEXT::eLinkStage);
			shaderInfo.setCodeType(vk::ShaderCodeTypeEXT::eSpirv);
			shaderInfo.setCodeSize(shaderCode.size());
			shaderInfo.setPCode(shaderCode.data());
			shaderInfo.setPName("main");

			if (!setLayouts.empty())
			{
				shaderInfo.setSetLayoutCount(setLayouts.size());
				shaderInfo.setPSetLayouts(setLayouts.data());
			}

			switch (shaderType)
			{
			case ShaderType::Vertex:
				shaderInfo.setStage(vk::ShaderStageFlagBits::eVertex);
				shaderInfo.setNextStage(vk::ShaderStageFlagBits::eFragment);
				break;
			case ShaderType::Pixel:
				shaderInfo.setStage(vk::ShaderStageFlagBits::eFragment);
				break;
			}

			vk::ResultValue<vk::ShaderEXT> createdShader = logicalDevice.createShaderEXT(shaderInfo, nullptr, dispatchLoader);

			if (createdShader.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to create shader from file: " << shaderFilename << "\n";
				return nullptr;
			}

			VkShaderEXT shaderHandle = createdShader.value;
			deletionQueue.push_back([this, shaderHandle, logicalDevice, dispatchLoader]() {
				logicalDevice.destroyShaderEXT(shaderHandle, nullptr, dispatchLoader);
				});

			return createdShader.value;
		}

		vk::CommandPool VulkanRenderer::CreateCommandPool(vk::Device logicalDevice, uint32_t queueFamilyIndex)
		{
			vk::CommandPoolCreateInfo commandPoolInfo = vk::CommandPoolCreateInfo(
				vk::CommandPoolCreateFlags() | vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
				queueFamilyIndex
			);

			vk::ResultValue<vk::CommandPool> createdCommandPool = logicalDevice.createCommandPool(commandPoolInfo);

			if (createdCommandPool.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to create Vulkan Command Pool.\n";
				return nullptr;
			}

			deletionQueue.push_back([this, logicalDevice, createdCommandPool]() {
				logicalDevice.destroyCommandPool(createdCommandPool.value);
				});

			return createdCommandPool.value;
		}

		vk::CommandBuffer VulkanRenderer::AllocateCommandBuffer(vk::Device logicalDevice, vk::CommandPool commandPool)
		{
			vk::CommandBufferAllocateInfo allocInfo = vk::CommandBufferAllocateInfo(
				commandPool,
				vk::CommandBufferLevel::ePrimary,
				1
				);

			vk::ResultValue<std::vector<vk::CommandBuffer, std::allocator<vk::CommandBuffer>>> allocatedCommandBuffer = logicalDevice.allocateCommandBuffers(allocInfo);

			if (allocatedCommandBuffer.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to allocate Vulkan Command Buffer.\n";
				return nullptr;
			}

			return allocatedCommandBuffer.value[0];
		}

		vk::VertexInputBindingDescription2EXT VulkanRenderer::Vertex::GetBindingDescription()
		{
			vk::VertexInputBindingDescription2EXT bindingDescription = {};
			bindingDescription.binding = 0;
			bindingDescription.stride = sizeof(Vertex);
			bindingDescription.inputRate = vk::VertexInputRate::eVertex;
			bindingDescription.divisor = 1;

			return bindingDescription;
		}

		std::array<vk::VertexInputAttributeDescription2EXT, 2> VulkanRenderer::Vertex::GetAttributeDescriptions()
		{
			std::array<vk::VertexInputAttributeDescription2EXT, 2> attributeDescriptions = {};
			attributeDescriptions[0].binding = 0;
			attributeDescriptions[0].location = 0;
			attributeDescriptions[0].format = vk::Format::eR32G32Sfloat;
			attributeDescriptions[0].offset = offsetof(Vertex, position);

			attributeDescriptions[1].binding = 0;
			attributeDescriptions[1].location = 1;
			attributeDescriptions[1].format = vk::Format::eR32G32Sfloat;
			attributeDescriptions[1].offset = offsetof(Vertex, texCoord);

			return attributeDescriptions;
		}

		VulkanRenderer::BufferInfo VulkanRenderer::CreateVertexBuffer(std::vector<Vertex> vertices, vk::Device logicalDevice, vk::PhysicalDevice physicalDevice)
		{
			BufferInfo bufferInfo;

			vk::BufferCreateInfo bufferCreateInfo{ };

			bufferCreateInfo.setSize(sizeof(vertices[0]) * vertices.size());
			bufferCreateInfo.setUsage(vk::BufferUsageFlagBits::eVertexBuffer);
			bufferCreateInfo.setSharingMode(vk::SharingMode::eExclusive);

			vk::ResultValue<vk::Buffer> createdBuffer = logicalDevice.createBuffer(bufferCreateInfo);

			if (createdBuffer.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to create vertex buffer.\n";
				return bufferInfo;
			}

			vk::MemoryRequirements memoryRequirements = logicalDevice.getBufferMemoryRequirements(createdBuffer.value);

			vk::MemoryAllocateInfo memoryAllocInfo{ };

			memoryAllocInfo.setAllocationSize(memoryRequirements.size);
			memoryAllocInfo.setMemoryTypeIndex(FindMemoryType(physicalDevice, memoryRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));

			vk::ResultValue<vk::DeviceMemory> allocatedMemory = logicalDevice.allocateMemory(memoryAllocInfo);

			if (allocatedMemory.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to allocate buffer memory.\n";
				logicalDevice.destroyBuffer(createdBuffer.value);
				return bufferInfo;
			}

			bufferInfo.buffer = createdBuffer.value;
			deletionQueue.push_back([this, logicalDevice, createdBuffer]() {
				logicalDevice.destroyBuffer(createdBuffer.value);
				});

			bufferInfo.memory = allocatedMemory.value;
			deletionQueue.push_back([this, logicalDevice, allocatedMemory]() {
				logicalDevice.freeMemory(allocatedMemory.value);
				});

			logicalDevice.bindBufferMemory(bufferInfo.buffer, bufferInfo.memory, 0);

			void* data = logicalDevice.mapMemory(bufferInfo.memory, 0, bufferCreateInfo.size).value;
			memcpy(data, vertices.data(), (size_t)bufferCreateInfo.size);
			logicalDevice.unmapMemory(bufferInfo.memory);

			return bufferInfo;
		}

		VulkanRenderer::BufferInfo VulkanRenderer::CreateIndexBuffer(std::vector<uint16_t> indices, vk::Device logicalDevice, vk::PhysicalDevice physicalDevice)
		{
			BufferInfo bufferInfo;

			vk::BufferCreateInfo bufferCreateInfo{ };

			bufferCreateInfo.setSize(sizeof(indices[0]) * indices.size());
			bufferCreateInfo.setUsage(vk::BufferUsageFlagBits::eIndexBuffer);
			bufferCreateInfo.setSharingMode(vk::SharingMode::eExclusive);

			vk::ResultValue<vk::Buffer> createdBuffer = logicalDevice.createBuffer(bufferCreateInfo);

			if (createdBuffer.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to create index buffer.\n";
				return bufferInfo;
			}

			vk::MemoryRequirements memoryRequirements = logicalDevice.getBufferMemoryRequirements(createdBuffer.value);

			vk::MemoryAllocateInfo memoryAllocInfo{ };

			memoryAllocInfo.setAllocationSize(memoryRequirements.size);
			memoryAllocInfo.setMemoryTypeIndex(FindMemoryType(physicalDevice, memoryRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));

			vk::ResultValue<vk::DeviceMemory> allocatedMemory = logicalDevice.allocateMemory(memoryAllocInfo);

			if (allocatedMemory.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to allocate buffer memory.\n";
				logicalDevice.destroyBuffer(createdBuffer.value);
				return bufferInfo;
			}

			bufferInfo.buffer = createdBuffer.value;
			deletionQueue.push_back([this, logicalDevice, createdBuffer]() {
				logicalDevice.destroyBuffer(createdBuffer.value);
				});

			bufferInfo.memory = allocatedMemory.value;
			deletionQueue.push_back([this, logicalDevice, allocatedMemory]() {
				logicalDevice.freeMemory(allocatedMemory.value);
				});

			logicalDevice.bindBufferMemory(bufferInfo.buffer, bufferInfo.memory, 0);

			void* data = logicalDevice.mapMemory(bufferInfo.memory, 0, bufferCreateInfo.size).value;
			memcpy(data, indices.data(), (size_t)bufferCreateInfo.size);
			logicalDevice.unmapMemory(bufferInfo.memory);

			return bufferInfo;
		}

		VulkanRenderer::BufferInfo VulkanRenderer::CreateBuffer(std::size_t size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties, vk::Device logicalDevice, vk::PhysicalDevice physicalDevice)
		{
			BufferInfo bufferInfo;

			vk::BufferCreateInfo bufferCreateInfo{};
			bufferCreateInfo.size = size;
			bufferCreateInfo.usage = usage;
			bufferCreateInfo.sharingMode = vk::SharingMode::eExclusive;

			vk::ResultValue<vk::Buffer> createdBuffer = logicalDevice.createBuffer(bufferCreateInfo);
			if (createdBuffer.result != vk::Result::eSuccess) {
				std::cerr << "Error: Failed to create buffer.\n";
				return bufferInfo;
			}

			vk::MemoryRequirements memoryRequirements = logicalDevice.getBufferMemoryRequirements(createdBuffer.value);
			vk::MemoryAllocateInfo memoryAllocInfo{};
			memoryAllocInfo.allocationSize = memoryRequirements.size;
			memoryAllocInfo.memoryTypeIndex = FindMemoryType(
				physicalDevice, memoryRequirements.memoryTypeBits,
				properties
			);

			vk::ResultValue<vk::DeviceMemory> allocatedMemory = logicalDevice.allocateMemory(memoryAllocInfo);
			if (allocatedMemory.result != vk::Result::eSuccess) {
				std::cerr << "Error: Failed to allocate buffer memory.\n";
				logicalDevice.destroyBuffer(createdBuffer.value);
				return bufferInfo;
			}

			bufferInfo.buffer = createdBuffer.value;
			deletionQueue.push_back([this, logicalDevice, createdBuffer]() {
				logicalDevice.destroyBuffer(createdBuffer.value);
				});

			bufferInfo.memory = allocatedMemory.value;
			deletionQueue.push_back([this, logicalDevice, allocatedMemory]() {
				logicalDevice.freeMemory(allocatedMemory.value);
				});

			bufferInfo.buffer = createdBuffer.value;
			bufferInfo.memory = allocatedMemory.value;
			logicalDevice.bindBufferMemory(bufferInfo.buffer, bufferInfo.memory, 0);

			bufferInfo.mappedMemory = logicalDevice.mapMemory(bufferInfo.memory, 0, bufferCreateInfo.size).value;

			return bufferInfo;
		}

		vk::DescriptorSetLayout VulkanRenderer::CreateDescriptorSetLayout(vk::Device logicalDevice)
		{
			vk::DescriptorSetLayoutBinding bitsetLayoutBinding{};
			bitsetLayoutBinding.binding = 0;
			bitsetLayoutBinding.descriptorType = vk::DescriptorType::eStorageBuffer;
			bitsetLayoutBinding.descriptorCount = 1;
			bitsetLayoutBinding.stageFlags = vk::ShaderStageFlagBits::eFragment;

			vk::DescriptorSetLayoutBinding gridInfoLayoutBinding{};
			gridInfoLayoutBinding.binding = 1;
			gridInfoLayoutBinding.descriptorType = vk::DescriptorType::eUniformBuffer;
			gridInfoLayoutBinding.descriptorCount = 1;
			gridInfoLayoutBinding.stageFlags = vk::ShaderStageFlagBits::eFragment;

			std::vector<vk::DescriptorSetLayoutBinding> bindings = {
				bitsetLayoutBinding,
				gridInfoLayoutBinding,
			};

			vk::DescriptorSetLayoutCreateInfo layoutInfo{};
			layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
			layoutInfo.pBindings = bindings.data();

			vk::DescriptorSetLayout descriptorSetLayout = VkCheck(logicalDevice.createDescriptorSetLayout(layoutInfo));

			deletionQueue.push_back([logicalDevice, descriptorSetLayout]() {
				logicalDevice.destroyDescriptorSetLayout(descriptorSetLayout);
				});

			return descriptorSetLayout;
		}

		vk::DescriptorPool VulkanRenderer::CreateDescriptorPool(vk::Device logicalDevice)
		{
			std::vector<vk::DescriptorPoolSize> poolSizes = {
				{vk::DescriptorType::eStorageBuffer, 1},
				{vk::DescriptorType::eUniformBuffer, 1}
			};

			vk::DescriptorPoolCreateInfo poolInfo{};
			poolInfo.poolSizeCount = 1;
			poolInfo.pPoolSizes = poolSizes.data();
			poolInfo.maxSets = 1;

			vk::DescriptorPool createdPool = VkCheck(logicalDevice.createDescriptorPool(poolInfo));

			deletionQueue.push_back([logicalDevice, createdPool]() {
				logicalDevice.destroyDescriptorPool(createdPool);
				});

			return createdPool;
		}

		vk::DescriptorSet VulkanRenderer::CreateDescriptorSet(vk::Device logicalDevice, vk::DescriptorPool descriptorPool, vk::DescriptorSetLayout descriptorSetLayout)
		{
			vk::DescriptorSetAllocateInfo allocInfo{};
			allocInfo.descriptorPool = descriptorPool;
			allocInfo.descriptorSetCount = 1;
			allocInfo.pSetLayouts = &descriptorSetLayout;

			return VkCheck(logicalDevice.allocateDescriptorSets(allocInfo)).front();
		}

		void VulkanRenderer::UpdateDescriptorSet(vk::Device logicalDevice, vk::DescriptorSet descriptorSet, vk::Buffer bitsetBuffer, vk::Buffer gridInfoBuffer)
		{
			vk::DescriptorBufferInfo bitsetBufferInfo{};
			bitsetBufferInfo.buffer = bitsetBuffer;
			bitsetBufferInfo.offset = 0;
			bitsetBufferInfo.range = VK_WHOLE_SIZE;

			// Grid info buffer
			vk::DescriptorBufferInfo gridInfoBufferInfo{};
			gridInfoBufferInfo.buffer = gridInfoBuffer;
			gridInfoBufferInfo.offset = 0;
			gridInfoBufferInfo.range = VK_WHOLE_SIZE;

			std::array<vk::WriteDescriptorSet, 2> descriptorWrites{};

			// Binding 0: Bitset
			descriptorWrites[0].dstSet = descriptorSet;
			descriptorWrites[0].dstBinding = 0;
			descriptorWrites[0].descriptorType = vk::DescriptorType::eStorageBuffer;
			descriptorWrites[0].descriptorCount = 1;
			descriptorWrites[0].pBufferInfo = &bitsetBufferInfo;

			// Binding 1: Grid Info
			descriptorWrites[1].dstSet = descriptorSet;
			descriptorWrites[1].dstBinding = 1;
			descriptorWrites[1].descriptorType = vk::DescriptorType::eUniformBuffer;
			descriptorWrites[1].descriptorCount = 1;
			descriptorWrites[1].pBufferInfo = &gridInfoBufferInfo;

			// Update the descriptor sets
			logicalDevice.updateDescriptorSets(descriptorWrites, nullptr);
		}

		uint32_t VulkanRenderer::FindMemoryType(vk::PhysicalDevice device, uint32_t typeFilter, vk::MemoryPropertyFlags properties)
		{
			vk::PhysicalDeviceMemoryProperties memoryProperties = device.getMemoryProperties();

			for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++) {
				if ((typeFilter & (1 << i)) && (memoryProperties.memoryTypes[i].propertyFlags & properties) == properties)
					return i;
			}

			std::cerr << "Error: Failed to find suitable memory.\n";
			return UINT32_MAX;
		}

		vk::PipelineLayout VulkanRenderer::CreatePipelineLayout(vk::Device logicalDevice, std::vector<vk::DescriptorSetLayout> descriptorSetLayouts)
		{
			vk::PipelineLayoutCreateInfo pipelineLayoutInfo{};
			pipelineLayoutInfo.setLayoutCount = descriptorSetLayouts.size();
			pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts.data();

			// Create the pipeline layout
			vk::PipelineLayout pipelineLayout = VkCheck(logicalDevice.createPipelineLayout(pipelineLayoutInfo));

			// Add to the deletion queue for cleanup
			deletionQueue.push_back([logicalDevice, pipelineLayout]() {
				logicalDevice.destroyPipelineLayout(pipelineLayout);
				});

			return pipelineLayout;
		}

#if defined ENABLE_VULKAN_VALIDATION_LAYER

		void VulkanRenderer::BindDebugMessenger(vk::Instance instance, vk::DispatchLoaderDynamic dispatchLoader)
		{
			vk::DebugUtilsMessengerCreateInfoEXT debugMessengerCreateInfo = vk::DebugUtilsMessengerCreateInfoEXT(
				vk::DebugUtilsMessengerCreateFlagsEXT(),
				vk::DebugUtilsMessageSeverityFlagBitsEXT::eError | vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo | vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose | vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
				vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
				OnValidationCallback,
				nullptr
			);

			vk::ResultValue<vk::DebugUtilsMessengerEXT> createdDebugMessenger = instance.createDebugUtilsMessengerEXT(debugMessengerCreateInfo, nullptr, dispatchLoader);

			if (createdDebugMessenger.result != vk::Result::eSuccess)
			{
				std::cerr << "Error: Failed to create Vulkan Debug Messenger.";
				return;
			}

			VkDebugUtilsMessengerEXT handle = createdDebugMessenger.value;
			deletionQueue.push_back([this, handle, instance, dispatchLoader]() {
				instance.destroyDebugUtilsMessengerEXT(handle, nullptr, dispatchLoader);
				});
		}

		VKAPI_ATTR VkBool32 VKAPI_CALL VulkanRenderer::OnValidationCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData)
		{
			std::cerr << "Validation Layer: " << pCallbackData->pMessage << "\n";
			return VK_FALSE;
		}

#endif

		void VulkanRenderer::Draw(std::vector<uint32_t> bitset)
		{
			if (m_swapchainInfo.outdated)
			{
				m_logicalDevice.waitIdle();
				m_swapchainInfo.ClearSwapchain();
				m_swapchainInfo = CreateSwapchain(m_logicalDevice, m_physicalDevice, m_targetSurface, m_targetWindow);
			}

			Frame& frame = m_frames[frameIndex];

			m_logicalDevice.waitForFences(frame.fenceRenderFinished, false, UINT64_MAX);

			vk::ResultValue<uint32_t> imageIndexResult = m_logicalDevice.acquireNextImageKHR(m_swapchainInfo.swapchain, UINT64_MAX, frame.semaphoreAquireImage, nullptr);

			if (imageIndexResult.result == vk::Result::eErrorOutOfDateKHR) 
			{
				m_swapchainInfo.outdated = true;
				return;
			}

			m_logicalDevice.resetFences(frame.fenceRenderFinished);

			memcpy(m_bitsetBuffer.mappedMemory, bitset.data(), bitset.size() * sizeof(uint32_t));

			frame.RecordCommandBuffer(imageIndexResult.value, m_vertexBufferInfo.buffer, { 0 }, m_indexBufferInfo.buffer, { 0 }, m_pipelineLayout, m_descriptorSet, m_indices.size(), m_shaders, m_swapchainInfo, m_dispatchLoader);
			vk::SubmitInfo submitInfo = {};
			submitInfo.commandBufferCount = 1;
			submitInfo.pCommandBuffers = &frame.commandBuffer;
			submitInfo.waitSemaphoreCount = 1;
			submitInfo.pWaitSemaphores = &frame.semaphoreAquireImage;
			submitInfo.signalSemaphoreCount = 1;
			submitInfo.pSignalSemaphores = &frame.semaphoreRenderFinished;
			vk::PipelineStageFlags waitStage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
			submitInfo.pWaitDstStageMask = &waitStage;
			m_graphicsQueue.submit(submitInfo, frame.fenceRenderFinished);

			vk::PresentInfoKHR presentInfo = {};
			presentInfo.swapchainCount = 1;
			presentInfo.pSwapchains = &m_swapchainInfo.swapchain;
			presentInfo.pImageIndices = &imageIndexResult.value;
			presentInfo.waitSemaphoreCount = 1;
			presentInfo.pWaitSemaphores = &frame.semaphoreRenderFinished;

			vk::Result result = m_graphicsQueue.presentKHR(presentInfo);

			if (result == vk::Result::eErrorOutOfDateKHR)
			{
				m_swapchainInfo.outdated = true;
				return;
			}

			frameIndex = frameIndex ^ 1;
		}

		void VulkanRenderer::Init(Window& targetWindow, Mathematics::Vector2<uint16_t> gridSize)
		{
			m_targetWindow = dynamic_cast<IVulkanSurface*>(&targetWindow);

			if (!m_targetWindow)
			{
				std::cerr << "Target Window is not a valid Vulkan surface.";
				return;
			}

			m_instance = CreateInstance(m_targetWindow);
			m_dispatchLoader = vk::DispatchLoaderDynamic(m_instance, vkGetInstanceProcAddr);

#if defined ENABLE_VULKAN_VALIDATION_LAYER
			BindDebugMessenger(m_instance, m_dispatchLoader);
#endif

			m_targetSurface = CreateSurface(m_instance, m_targetWindow);

			m_physicalDevice = SelectPhysicalDevice(m_instance);
			m_logicalDevice = CreateLogicalDevice(m_physicalDevice, m_targetSurface);

			m_graphicsQueueFamilyIndex = FindQueueFamilyIndex(m_physicalDevice, m_targetSurface, vk::QueueFlagBits::eGraphics);
			m_graphicsQueue = m_logicalDevice.getQueue(m_graphicsQueueFamilyIndex, 0);

			m_swapchainInfo = CreateSwapchain(m_logicalDevice, m_physicalDevice, m_targetSurface, m_targetWindow);

			m_commandPool = CreateCommandPool(m_logicalDevice, m_graphicsQueueFamilyIndex);

			for (uint32_t i = 0; i < 2; ++i)
			{
				vk::CommandBuffer commandBuffer = AllocateCommandBuffer(m_logicalDevice, m_commandPool);
				m_frames.push_back(CreateFrame(commandBuffer));
			}

			m_vertexBufferInfo = CreateVertexBuffer(m_vertices, m_logicalDevice, m_physicalDevice);
			m_indexBufferInfo = CreateIndexBuffer(m_indices, m_logicalDevice, m_physicalDevice);

			m_bitsetBuffer = CreateBuffer((((gridSize.x * gridSize.y) + 31) / 32) * sizeof(uint32_t), vk::BufferUsageFlagBits::eStorageBuffer, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, m_logicalDevice, m_physicalDevice);
			m_gridInfoBuffer = CreateBuffer(sizeof(GridInfo), vk::BufferUsageFlagBits::eUniformBuffer, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, m_logicalDevice, m_physicalDevice);

			GridInfo gridInfo { gridSize.x, gridSize.y };

			memcpy(m_gridInfoBuffer.mappedMemory, &gridInfo, sizeof(gridInfo));

			vk::DescriptorSetLayout descriptorLayout = CreateDescriptorSetLayout(m_logicalDevice);
			vk::DescriptorPool descriptorPool = CreateDescriptorPool(m_logicalDevice);
			m_descriptorSet = CreateDescriptorSet(m_logicalDevice, descriptorPool, descriptorLayout);
			UpdateDescriptorSet(m_logicalDevice, m_descriptorSet, m_bitsetBuffer.buffer, m_gridInfoBuffer.buffer);

			m_shaders.push_back(CreateShaderObject(m_logicalDevice, "shaders/shader.vert.spv", { descriptorLayout }, ShaderType::Vertex, m_dispatchLoader));
			m_shaders.push_back(CreateShaderObject(m_logicalDevice, "shaders/shader.frag.spv", { descriptorLayout }, ShaderType::Pixel, m_dispatchLoader));

			m_pipelineLayout = CreatePipelineLayout(m_logicalDevice, { descriptorLayout });
		}

		void VulkanRenderer::HandleSurfaceResized(Mathematics::Vector2<int> newWindowSize)
		{
			m_swapchainInfo.outdated = true;
		}

		VulkanRenderer::VulkanRenderer() { }

		VulkanRenderer::~VulkanRenderer()
		{
			m_logicalDevice.unmapMemory(m_bitsetBuffer.memory);
			m_logicalDevice.unmapMemory(m_gridInfoBuffer.memory);

			m_swapchainInfo.ClearSwapchain();

			while (!deletionQueue.empty())
			{
				deletionQueue.back()();
				deletionQueue.pop_back();
			}
		}
	}
}