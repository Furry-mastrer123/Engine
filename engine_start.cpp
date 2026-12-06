#define GLFW_INCLUDE_VULKAN // for normal glfwExtensions (Vulkan supporting)
#define DEBUG
// #define RELEASE

#include <GLFW/glfw3.h>
#include <iostream>
#include <ostream>
#include <set>
#include <vector>
#include <vulkan/vulkan.h>

import base_render;

int main(int argc, char *argv[]) {
  // Initiating glfw
  if (glfwInit() != GLFW_TRUE) {
    std::cerr << "GLFW initialization failed" << std::endl;
  }

  // detailing glfw setting to Vulkan, which is already installed
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  // creating base window
  GLFWwindow *window =
      glfwCreateWindow(640, 480, "HYI ENGINE", nullptr, nullptr);
  // if window wasn't created or there arose some mistake => close it
  if (window == nullptr) {
    std::cerr << "Window creation failed" << std::endl;
    glfwTerminate();
    return -1;
  }

  // creating app info
  VkApplicationInfo appInfo{};
  appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  appInfo.pApplicationName = "HYI Engine";
  appInfo.applicationVersion = VK_MAKE_VERSION(0, 0, 1);
  appInfo.pEngineName = "No Engine";
  appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.apiVersion = VK_API_VERSION_1_0;

  // looking if our glfw supports Vulkan
  uint32_t glfwExtensionCount = 0;
  const char **glfwExtensions =
      glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

  // instance
  VkInstanceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  createInfo.pApplicationInfo = &appInfo;
  createInfo.enabledExtensionCount = glfwExtensionCount;
  createInfo.ppEnabledExtensionNames = glfwExtensions;

  VkInstance instance = VK_NULL_HANDLE;
  if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
    std::cerr << "Failed to create Vulkan instance!" << std::endl;
    return -1;
  }
  std::cout << "Vulkan Instance created!" << std::endl;

  // surface
  VkSurfaceKHR surface = VK_NULL_HANDLE;
  if (glfwCreateWindowSurface(instance, window, nullptr, &surface) !=
      VK_SUCCESS) {
    std::cerr << "GLFW window surface creation failed" << std::endl;
    return -1;
  }

  // hou many gpu do we have
  uint32_t Device_Count = 0; // in library itself uint32 is set in parameters
  vkEnumeratePhysicalDevices(instance, &Device_Count, nullptr);
  if (Device_Count == 0) {
    std::cout << "could not found any graphics device" << std::endl;
    return -1;
  }

  // looking for real gpu
  std::vector<VkPhysicalDevice> devices(Device_Count);
  vkEnumeratePhysicalDevices(instance, &Device_Count, devices.data());
  VkPhysicalDevice physical_device = devices[0]; // first device found

  // checking properties of gpu, if DEBUG
#ifdef DEBUG
  for (int i = 0; i < Device_Count; i++) {
    VkPhysicalDeviceProperties physical_deviceProperties;
    vkGetPhysicalDeviceProperties(devices[i], &physical_deviceProperties);
    std::cout << physical_deviceProperties.deviceName << std::endl;
  }
#endif

  // creating queues for gpu (analyzing which we should refer to)
  // queue also used to upload textures (every in its oun queue)
  // overall it's something like threads
  uint32_t queueFamilyCount = 0;
  // filling queue family count
  vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &queueFamilyCount,
                                           nullptr);
  // creating vector for understanding which queues are videos and which are not
  std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
  // filling queue families
  vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &queueFamilyCount,
                                           queueFamilies.data());
  // looking for queue family that supports drawing
  uint32_t graphicsfamily = -1;
  uint32_t presentqueuefamily = -1;
  for (int i = 0; i < queueFamilyCount; i++) {
    // checking for queue family that supports our surface
    VkBool32 presentSupported = false;
    vkGetPhysicalDeviceSurfaceSupportKHR(physical_device, i, surface,
                                         &presentSupported);
    if (presentSupported) {
      presentqueuefamily = i; // for more accuracy, mostly not used
#ifdef DEBUG
      std::cout << std::format("present queue family (displaying) {} ", i)
                << std::endl;
#endif
    }

    if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      graphicsfamily = i;
#ifdef RELEASE // if we don't need to log for checking stats
      break;
#endif
    }
#ifdef DEBUG
    std::cout << std::format("queue {} threads count is : ", i)
              << queueFamilies[i].queueCount << std::endl;
    std::cout << std::format("queue {} flags is: ", i);
    if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      std::cout << "Graphics render" << std::endl;
    } else if (queueFamilies[i].queueFlags & VK_QUEUE_COMPUTE_BIT) {
      std::cout << "Computing threads" << std::endl;
    } else if (queueFamilies[i].queueFlags & VK_QUEUE_TRANSFER_BIT) {
      std::cout << "Transfer  (from ram and vram)" << std::endl;
    } else if (queueFamilies[i].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT) {
      std::cout << "Sparse bindings for big textures and open worlds"
                << std::endl;
    } else if (queueFamilies[i].queueFlags & VK_QUEUE_PROTECTED_BIT) {
      std::cout << "Protected threads for ban things like screenshots"
                << std::endl;
    }
#endif
  }

  // checking if we didn't find suitable queue family
  if (graphicsfamily == -1) {
    std::cerr << "Could not find graphics queue family" << std::endl;
    return -1;
  }

  std::vector<VkDeviceQueueCreateInfo> queueCreateInfos = {};
  // prioritating queues
  float queuePriorities = 1.0f;
  std::set<uint32_t> uniqueQueueFamilies = {presentqueuefamily, graphicsfamily};
  for (uint32_t queueFamily : uniqueQueueFamilies) {
    VkDeviceQueueCreateInfo queueCreateInfo = {};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = queueFamily;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriorities;
    queueCreateInfos.emplace_back(queueCreateInfo);
  }

  // features our device supports (empty for no specs for engine)
  VkPhysicalDeviceFeatures physicalDeviceFeatures = {};

  // filling info about device
  VkDeviceCreateInfo deviceCreateInfo = {}; // info about logical device
  deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  deviceCreateInfo.pQueueCreateInfos = queueCreateInfos.data();
  deviceCreateInfo.queueCreateInfoCount =
      static_cast<uint32_t>(uniqueQueueFamilies.size());
  deviceCreateInfo.pEnabledFeatures = &physicalDeviceFeatures;
  deviceCreateInfo.enabledExtensionCount = 0; // for now
  const char *deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  deviceCreateInfo.enabledExtensionCount = 1;
  deviceCreateInfo.ppEnabledExtensionNames = deviceExtensions;

  // creating logical devices
  VkDevice device = VK_NULL_HANDLE;
  if (vkCreateDevice(physical_device, &deviceCreateInfo, nullptr, &device) !=
      VK_SUCCESS) {
    std::cerr << "Failed to create logical device" << std::endl;
    return -1;
  }

  // powering up swapchains
  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkSwapchainCreateInfoKHR swapchainCreateInfo = {};
  swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  swapchainCreateInfo.surface = surface;
  swapchainCreateInfo.compositeAlpha =
      VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; // all images are not opaque
  swapchainCreateInfo.clipped =
      VK_TRUE; // not on the screen = not render(can even distinguish parts of
               // the objects)
  swapchainCreateInfo.oldSwapchain =
      VK_NULL_HANDLE; // when surface changes (deleting previous)
  swapchainCreateInfo.imageUsage =
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; // shows Vulkan that in this
                                           // swapchain will be stored colored
                                           // images
  swapchainCreateInfo.imageArrayLayers =
      1; // will there be background, foreground and etc or just one lay;
  // not always needed
  if (graphicsfamily != presentqueuefamily) { // if drawing and displaying is in
                                              // dtfferent families (can be
                                              // other logic with families -
                                              // computing, transfer and other)
    uint32_t queuefamilyindexes[] = {graphicsfamily, presentqueuefamily};
    swapchainCreateInfo.queueFamilyIndexCount =
        sizeof(queuefamilyindexes); // how many families we need
    swapchainCreateInfo.imageSharingMode =
        VK_SHARING_MODE_CONCURRENT; // threads can share their info
    swapchainCreateInfo.pQueueFamilyIndices = queuefamilyindexes;
  } else {
    swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  }

  uint32_t PresentModeCount;
  vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface,
                                            &PresentModeCount, nullptr);
  std::vector<VkPresentModeKHR> PresentModes(PresentModeCount);
  vkGetPhysicalDeviceSurfacePresentModesKHR(
      physical_device, surface, &PresentModeCount, PresentModes.data());
  VkPresentModeKHR presentmode =
      VK_PRESENT_MODE_FIFO_KHR; // images goes in a circle
  // VkPresentModeKHR presentmode = VK_PRESENT_MODE_MAILBOX_KHR - last images
  // in line are being redrown, if there is some more time
  for (VkPresentModeKHR actualmode : PresentModes) {
    if (actualmode == VK_PRESENT_MODE_MAILBOX_KHR) {
      presentmode = actualmode;
      break;
    }
  }
  swapchainCreateInfo.presentMode = presentmode;

  // format
  uint32_t FormatCount = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &FormatCount,
                                       nullptr);
  std::vector<VkSurfaceFormatKHR> Formats(FormatCount);
  vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &FormatCount,
                                       Formats.data());
  vkCreateSwapchainKHR(device, &swapchainCreateInfo, nullptr, &swapchain);
  VkSurfaceFormatKHR surfaceformat = Formats[0];
  for (VkSurfaceFormatKHR actualformat : Formats) {
    if (actualformat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR &&
        actualformat.format == VK_FORMAT_B8G8R8_SRGB) {
      surfaceformat = actualformat;
      break;
    }
  }
  swapchainCreateInfo.imageFormat = surfaceformat;
  swapchainCreateInfo.presentMode = presentmode;

  // getting queue itself
  VkQueue graphicsQueue = VK_NULL_HANDLE;
  vkGetDeviceQueue(device, graphicsfamily, 0, &graphicsQueue);
  std::cout << "Queue and logical device created" << std::endl;

  // base event for window loop
  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();
  }
  std::cout << "VkInstance was created!" << std::endl;
  // closing window
  glfwDestroyWindow(window);

  // deleting glfw object and VkDevice (closing it)
  glfwTerminate();
  vkDestroyDevice(device, nullptr);
  vkDestroySurfaceKHR(instance, surface, nullptr);
  vkDestroyInstance(instance, nullptr);
  return 0;
}