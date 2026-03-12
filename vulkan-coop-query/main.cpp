#include <vulkan/vulkan.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

const char* vkResultString(VkResult result) {
  switch (result) {
    case VK_SUCCESS:
      return "VK_SUCCESS";
    case VK_INCOMPLETE:
      return "VK_INCOMPLETE";
    case VK_ERROR_EXTENSION_NOT_PRESENT:
      return "VK_ERROR_EXTENSION_NOT_PRESENT";
    default:
      return "VK_UNKNOWN_RESULT";
  }
}

const char* componentTypeString(VkComponentTypeKHR type) {
  switch (type) {
    case VK_COMPONENT_TYPE_FLOAT16_KHR:
      return "float16";
    case VK_COMPONENT_TYPE_FLOAT32_KHR:
      return "float32";
    case VK_COMPONENT_TYPE_FLOAT64_KHR:
      return "float64";
    case VK_COMPONENT_TYPE_SINT8_KHR:
      return "sint8";
    case VK_COMPONENT_TYPE_SINT16_KHR:
      return "sint16";
    case VK_COMPONENT_TYPE_SINT32_KHR:
      return "sint32";
    case VK_COMPONENT_TYPE_SINT64_KHR:
      return "sint64";
    case VK_COMPONENT_TYPE_UINT8_KHR:
      return "uint8";
    case VK_COMPONENT_TYPE_UINT16_KHR:
      return "uint16";
    case VK_COMPONENT_TYPE_UINT32_KHR:
      return "uint32";
    case VK_COMPONENT_TYPE_UINT64_KHR:
      return "uint64";
    default:
      return "unknown";
  }
}

const char* scopeString(VkScopeKHR scope) {
  switch (scope) {
    case VK_SCOPE_DEVICE_KHR:
      return "device";
    case VK_SCOPE_WORKGROUP_KHR:
      return "workgroup";
    case VK_SCOPE_SUBGROUP_KHR:
      return "subgroup";
    case VK_SCOPE_QUEUE_FAMILY_KHR:
      return "queue_family";
    default:
      return "unknown";
  }
}

bool hasExtension(const std::vector<VkExtensionProperties>& exts, const char* needle) {
  for (const auto& ext : exts) {
    if (std::strcmp(ext.extensionName, needle) == 0) {
      return true;
    }
  }
  return false;
}

}  // namespace

int main() {
  VkApplicationInfo app_info{};
  app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app_info.pApplicationName = "vulkan-coop-query";
  app_info.apiVersion = VK_API_VERSION_1_3;

  VkInstanceCreateInfo instance_info{};
  instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  instance_info.pApplicationInfo = &app_info;

  VkInstance instance = VK_NULL_HANDLE;
  VkResult result = vkCreateInstance(&instance_info, nullptr, &instance);
  if (result != VK_SUCCESS) {
    std::cerr << "vkCreateInstance failed: " << vkResultString(result) << "\n";
    return 1;
  }

  uint32_t gpu_count = 0;
  result = vkEnumeratePhysicalDevices(instance, &gpu_count, nullptr);
  if (result != VK_SUCCESS || gpu_count == 0) {
    std::cerr << "vkEnumeratePhysicalDevices failed: " << vkResultString(result) << "\n";
    vkDestroyInstance(instance, nullptr);
    return 1;
  }

  std::vector<VkPhysicalDevice> gpus(gpu_count);
  vkEnumeratePhysicalDevices(instance, &gpu_count, gpus.data());

  VkPhysicalDevice selected = VK_NULL_HANDLE;
  VkPhysicalDeviceProperties selected_props{};
  std::vector<VkExtensionProperties> selected_exts;

  for (const auto& gpu : gpus) {
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(gpu, &props);

    if (props.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU || props.vendorID != 0x1002) {
      continue;
    }

    uint32_t ext_count = 0;
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &ext_count, nullptr);
    std::vector<VkExtensionProperties> exts(ext_count);
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &ext_count, exts.data());

    if (hasExtension(exts, VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)) {
      selected = gpu;
      selected_props = props;
      selected_exts = std::move(exts);
      break;
    }
  }

  if (selected == VK_NULL_HANDLE) {
    std::cerr << "No discrete AMD GPU with VK_KHR_cooperative_matrix found.\n";
    vkDestroyInstance(instance, nullptr);
    return 2;
  }

  std::cout << "device: " << selected_props.deviceName << "\n";
  std::cout << "api_version: " << VK_VERSION_MAJOR(selected_props.apiVersion) << "."
            << VK_VERSION_MINOR(selected_props.apiVersion) << "."
            << VK_VERSION_PATCH(selected_props.apiVersion) << "\n";
  std::cout << "has_vk_khr_cooperative_matrix: true\n";
  std::cout << "has_vk_ext_shader_float8: "
            << (hasExtension(selected_exts, "VK_EXT_shader_float8") ? "true" : "false") << "\n";

  auto get_props = reinterpret_cast<PFN_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR>(
      vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR"));
  if (!get_props) {
    std::cerr << "vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR not available.\n";
    vkDestroyInstance(instance, nullptr);
    return 3;
  }

  uint32_t prop_count = 0;
  result = get_props(selected, &prop_count, nullptr);
  if (result != VK_SUCCESS || prop_count == 0) {
    std::cerr << "cooperative matrix property query failed: " << vkResultString(result) << "\n";
    vkDestroyInstance(instance, nullptr);
    return 4;
  }

  std::vector<VkCooperativeMatrixPropertiesKHR> props(prop_count);
  for (auto& prop : props) {
    prop.sType = VK_STRUCTURE_TYPE_COOPERATIVE_MATRIX_PROPERTIES_KHR;
  }
  result = get_props(selected, &prop_count, props.data());
  if (result != VK_SUCCESS) {
    std::cerr << "cooperative matrix property read failed: " << vkResultString(result) << "\n";
    vkDestroyInstance(instance, nullptr);
    return 5;
  }

  std::cout << "cooperative_matrix_property_count: " << prop_count << "\n";
  for (uint32_t i = 0; i < prop_count; ++i) {
    const auto& prop = props[i];
    std::cout << "[" << i << "] "
              << "M=" << prop.MSize << " "
              << "N=" << prop.NSize << " "
              << "K=" << prop.KSize << " "
              << "A=" << componentTypeString(prop.AType) << " "
              << "B=" << componentTypeString(prop.BType) << " "
              << "C=" << componentTypeString(prop.CType) << " "
              << "R=" << componentTypeString(prop.ResultType) << " "
              << "scope=" << scopeString(prop.scope) << " "
              << "sat=" << (prop.saturatingAccumulation ? "true" : "false") << "\n";
  }

  vkDestroyInstance(instance, nullptr);
  return 0;
}
