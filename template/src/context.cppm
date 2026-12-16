module;
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

module app.renderer:context;
import std;
import vulkan_hpp;

import app.capabilities;

namespace app
{

// Both layers and extensions expose names, but in different Vulkan fields.
template <std::ranges::input_range Properties, typename Name>
    requires std::invocable<Name, std::ranges::range_reference_t<Properties>>
void requireNames(std::span<const char *const> names, const Properties &properties, Name name)
{
	auto available = properties | std::views::transform(name);
	for (std::string_view required : names)
		if (!std::ranges::contains(available, required))
			throw std::runtime_error(std::format("Missing Vulkan requirement: {}", required));
}
constexpr bool       enableValidationLayers = APP_ENABLE_DIAGNOSTICS;
constexpr std::array validationLayers{"VK_LAYER_KHRONOS_validation"};

struct GlfwRuntime
{
	GlfwRuntime()
	{
		if (!glfwInit())
			throw std::runtime_error("Cannot initialize GLFW");
	}
	~GlfwRuntime()
	{
		glfwTerminate();
	}
	GlfwRuntime(const GlfwRuntime &)            = delete;
	GlfwRuntime &operator=(const GlfwRuntime &) = delete;
};

using Window = std::unique_ptr<GLFWwindow, decltype(&glfwDestroyWindow)>;
Window openWindow()
{
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	Window window(glfwCreateWindow(800, 600, "Hello Triangle", nullptr, nullptr), glfwDestroyWindow);
	if (!window)
		throw std::runtime_error("Cannot create GLFW window");
	return window;
}

// Destruction runs in reverse declaration order: device before surface before instance.
struct Context
{
	GLFWwindow                      *window;
	vk::raii::Context                context;
	vk::raii::Instance               instance                = nullptr;
	vk::raii::DebugUtilsMessengerEXT debugMessenger          = nullptr;
	vk::raii::SurfaceKHR             surface                 = nullptr;
	vk::raii::PhysicalDevice         physicalDevice          = nullptr;
	vk::raii::Device                 device                  = nullptr;
	uint32_t                         queueIndex              = 0;
	vk::raii::Queue                  queue                   = nullptr;
	std::vector<const char *>        requiredDeviceExtension = {vk::KHRSwapchainExtensionName};

	explicit Context(GLFWwindow *handle) : window(handle)
	{
		createInstance();
		setupDebugMessenger();
		createSurface();
		auto selected  = selectDevice(instance, *surface);
		physicalDevice = std::move(selected.gpu);
		queueIndex     = selected.family;
		createLogicalDevice();
	}

  private:
	void createInstance()
	{
		constexpr vk::ApplicationInfo appInfo{
		    .pApplicationName   = "Hello Triangle",
		    .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		    .pEngineName        = "No Engine",
		    .engineVersion      = VK_MAKE_VERSION(1, 0, 0),
		    .apiVersion         = vk::ApiVersion13};

		// Get the required layers
		std::vector<char const *> requiredLayers;
		if (enableValidationLayers)
		{
			requiredLayers.assign(validationLayers.begin(), validationLayers.end());
		}

		auto requiredExtensions = getRequiredInstanceExtensions();
		if constexpr (enableValidationLayers)
			requireNames(requiredLayers, context.enumerateInstanceLayerProperties(), [](const auto &layer) {
				return layer.layerName.data();
			});
		requireNames(requiredExtensions, context.enumerateInstanceExtensionProperties(), [](const auto &ext) {
			return ext.extensionName.data();
		});

		vk::InstanceCreateInfo createInfo{
		    .pApplicationInfo        = &appInfo,
		    .enabledLayerCount       = static_cast<uint32_t>(requiredLayers.size()),
		    .ppEnabledLayerNames     = requiredLayers.data(),
		    .enabledExtensionCount   = static_cast<uint32_t>(requiredExtensions.size()),
		    .ppEnabledExtensionNames = requiredExtensions.data()};
		instance = vk::raii::Instance(context, createInfo);
	}

	void setupDebugMessenger()
	{
		if (!enableValidationLayers)
			return;

		vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
		    vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
		vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
		    vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
		    vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
		vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
		    .messageSeverity = severityFlags, .messageType = messageTypeFlags, .pfnUserCallback = &debugCallback};
		debugMessenger = instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
	}

	void createSurface()
	{
		VkSurfaceKHR _surface;
		if (glfwCreateWindowSurface(*instance, window, nullptr, &_surface) != 0)
		{
			throw std::runtime_error("failed to create window surface!");
		}
		surface = vk::raii::SurfaceKHR(instance, _surface);
	}

	void createLogicalDevice()
	{
		// query for Vulkan 1.3 features
		vk::StructureChain<
		    vk::PhysicalDeviceFeatures2,
		    vk::PhysicalDeviceVulkan11Features,
		    vk::PhysicalDeviceVulkan13Features,
		    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
		    featureChain = {
		        {},                                                          // vk::PhysicalDeviceFeatures2
		        {.shaderDrawParameters = true},                              // vk::PhysicalDeviceVulkan11Features
		        {.synchronization2 = true, .dynamicRendering = true},        // vk::PhysicalDeviceVulkan13Features
		        {.extendedDynamicState = true}        // vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
		};

		// create a Device
		float                     queuePriority = 0.5f;
		vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
		    .queueFamilyIndex = queueIndex, .queueCount = 1, .pQueuePriorities = &queuePriority};
		vk::DeviceCreateInfo deviceCreateInfo{
		    .pNext                   = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
		    .queueCreateInfoCount    = 1,
		    .pQueueCreateInfos       = &deviceQueueCreateInfo,
		    .enabledExtensionCount   = static_cast<uint32_t>(requiredDeviceExtension.size()),
		    .ppEnabledExtensionNames = requiredDeviceExtension.data()};

		device = vk::raii::Device(physicalDevice, deviceCreateInfo);
		queue  = vk::raii::Queue(device, queueIndex, 0);
	}

	std::vector<const char *> getRequiredInstanceExtensions()
	{
		uint32_t glfwExtensionCount = 0;
		auto     glfwExtensions     = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		if (!glfwExtensions)
			throw std::runtime_error("GLFW cannot present Vulkan surfaces");
		std::vector extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
		if (enableValidationLayers)
		{
			extensions.push_back(vk::EXTDebugUtilsExtensionName);
		}

		return extensions;
	}

	static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
	    vk::DebugUtilsMessageSeverityFlagBitsEXT      severity,
	    vk::DebugUtilsMessageTypeFlagsEXT             type,
	    const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData,
	    void *)
	{
		if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError ||
		    severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning)
		{
			std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage
			          << std::endl;
		}

		return vk::False;
	}
};

}        // namespace app
