export module app.capabilities;
import std;
import vulkan_hpp;

export namespace app
{
// Probe each device once. A successful result carries the queue used at creation.
struct Selection
{
	vk::raii::PhysicalDevice gpu;
	std::uint32_t            family;
};

std::expected<std::uint32_t, std::string_view> inspect(const vk::raii::PhysicalDevice &gpu, vk::SurfaceKHR surface)
{
	if (gpu.getProperties().apiVersion < vk::ApiVersion13)
		return std::unexpected("requires Vulkan 1.3");
	const auto extensions = gpu.enumerateDeviceExtensionProperties();
	if (!std::ranges::any_of(extensions, [](const auto &ext) {
		    return std::string_view(ext.extensionName.data()) == vk::KHRSwapchainExtensionName;
	    }))
		return std::unexpected("missing VK_KHR_swapchain");

	const auto features = gpu.getFeatures2<
	    vk::PhysicalDeviceFeatures2,
	    vk::PhysicalDeviceVulkan11Features,
	    vk::PhysicalDeviceVulkan13Features,
	    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
	const auto &v13 = features.get<vk::PhysicalDeviceVulkan13Features>();
	if (!v13.dynamicRendering || !v13.synchronization2 ||
	    !features.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters ||
	    !features.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState)
		return std::unexpected("missing required rendering features");

	const auto families = gpu.getQueueFamilyProperties();
	for (auto [index, family] : families | std::views::enumerate)
	{
		if ((family.queueFlags & vk::QueueFlagBits::eGraphics) && gpu.getSurfaceSupportKHR(index, surface))
			return static_cast<std::uint32_t>(index);
	}
	return std::unexpected("no combined graphics/presentation queue");
}

Selection selectDevice(const vk::raii::Instance &instance, vk::SurfaceKHR surface)
{
	std::string reason = "No suitable GPU";
	for (auto &gpu : instance.enumeratePhysicalDevices())
	{
		auto family = inspect(gpu, surface);
		if (family)
			return {std::move(gpu), *family};
		reason += std::format("\n{}: {}", gpu.getProperties().deviceName.data(), family.error());
	}
	throw std::runtime_error(reason);
}
}        // namespace app
