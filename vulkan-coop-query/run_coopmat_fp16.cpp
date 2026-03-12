#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr uint32_t kMatrixDim = 16;
constexpr size_t kElemCount = kMatrixDim * kMatrixDim;
constexpr size_t kBufferBytes = kElemCount * sizeof(uint16_t);

const char* vkResultString(VkResult result) {
  switch (result) {
    case VK_SUCCESS:
      return "VK_SUCCESS";
    default:
      return "VK_UNKNOWN_RESULT";
  }
}

void check(VkResult result, const char* what) {
  if (result != VK_SUCCESS) {
    throw std::runtime_error(std::string(what) + ": " + vkResultString(result));
  }
}

std::vector<uint32_t> readSpv(const char* path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    throw std::runtime_error(std::string("failed to open SPIR-V file: ") + path);
  }
  const auto size = static_cast<size_t>(file.tellg());
  file.seekg(0);
  std::vector<uint32_t> data(size / sizeof(uint32_t));
  file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size));
  return data;
}

std::string resolveShaderPath(const char* argv0, const char* filename) {
  namespace fs = std::filesystem;

  const fs::path local_path(filename);
  if (fs::exists(local_path)) {
    return local_path.string();
  }

  if (argv0 != nullptr && *argv0 != '\0') {
    const fs::path exe_dir = fs::absolute(argv0).parent_path();
    const fs::path exe_relative = exe_dir / filename;
    if (fs::exists(exe_relative)) {
      return exe_relative.string();
    }
  }

  throw std::runtime_error(std::string("failed to locate SPIR-V file: ") + filename);
}

uint32_t findMemoryType(VkPhysicalDevice gpu, uint32_t bits, VkMemoryPropertyFlags flags) {
  VkPhysicalDeviceMemoryProperties mem_props{};
  vkGetPhysicalDeviceMemoryProperties(gpu, &mem_props);
  for (uint32_t i = 0; i < mem_props.memoryTypeCount; ++i) {
    const bool type_ok = (bits & (1u << i)) != 0;
    const bool flags_ok = (mem_props.memoryTypes[i].propertyFlags & flags) == flags;
    if (type_ok && flags_ok) {
      return i;
    }
  }
  throw std::runtime_error("no suitable memory type found");
}

struct Buffer {
  VkBuffer buffer = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  void* mapped = nullptr;
};

Buffer createBuffer(VkPhysicalDevice gpu, VkDevice device, size_t size, VkBufferUsageFlags usage) {
  Buffer out;

  VkBufferCreateInfo buffer_info{};
  buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  buffer_info.size = size;
  buffer_info.usage = usage;
  buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  check(vkCreateBuffer(device, &buffer_info, nullptr, &out.buffer), "vkCreateBuffer");

  VkMemoryRequirements mem_req{};
  vkGetBufferMemoryRequirements(device, out.buffer, &mem_req);

  VkMemoryAllocateInfo alloc_info{};
  alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  alloc_info.allocationSize = mem_req.size;
  alloc_info.memoryTypeIndex =
      findMemoryType(gpu, mem_req.memoryTypeBits,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  check(vkAllocateMemory(device, &alloc_info, nullptr, &out.memory), "vkAllocateMemory");
  check(vkBindBufferMemory(device, out.buffer, out.memory, 0), "vkBindBufferMemory");
  check(vkMapMemory(device, out.memory, 0, size, 0, &out.mapped), "vkMapMemory");
  return out;
}

float halfToFloat(uint16_t h) {
  const uint32_t sign = (h & 0x8000u) << 16;
  uint32_t exp = (h >> 10) & 0x1fu;
  uint32_t mant = h & 0x3ffu;

  uint32_t out = 0;
  if (exp == 0) {
    if (mant == 0) {
      out = sign;
    } else {
      exp = 1;
      while ((mant & 0x400u) == 0) {
        mant <<= 1;
        --exp;
      }
      mant &= 0x3ffu;
      out = sign | ((exp + (127 - 15)) << 23) | (mant << 13);
    }
  } else if (exp == 0x1fu) {
    out = sign | 0x7f800000u | (mant << 13);
  } else {
    out = sign | ((exp + (127 - 15)) << 23) | (mant << 13);
  }

  float f = 0.0f;
  std::memcpy(&f, &out, sizeof(f));
  return f;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    VkApplicationInfo app_info{};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = "run_coopmat_fp16";
    app_info.apiVersion = VK_API_VERSION_1_3;

    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &app_info;

    VkInstance instance = VK_NULL_HANDLE;
    check(vkCreateInstance(&instance_info, nullptr, &instance), "vkCreateInstance");

    uint32_t gpu_count = 0;
    check(vkEnumeratePhysicalDevices(instance, &gpu_count, nullptr), "vkEnumeratePhysicalDevices(count)");
    std::vector<VkPhysicalDevice> gpus(gpu_count);
    check(vkEnumeratePhysicalDevices(instance, &gpu_count, gpus.data()), "vkEnumeratePhysicalDevices(list)");

    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    uint32_t queue_family_index = UINT32_MAX;
    for (const auto& candidate : gpus) {
      VkPhysicalDeviceProperties props{};
      vkGetPhysicalDeviceProperties(candidate, &props);
      if (props.vendorID != 0x1002 || props.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
        continue;
      }

      uint32_t qf_count = 0;
      vkGetPhysicalDeviceQueueFamilyProperties(candidate, &qf_count, nullptr);
      std::vector<VkQueueFamilyProperties> qf_props(qf_count);
      vkGetPhysicalDeviceQueueFamilyProperties(candidate, &qf_count, qf_props.data());
      for (uint32_t i = 0; i < qf_count; ++i) {
        if ((qf_props[i].queueFlags & VK_QUEUE_COMPUTE_BIT) != 0) {
          gpu = candidate;
          queue_family_index = i;
          std::cout << "device: " << props.deviceName << "\n";
          break;
        }
      }
      if (gpu != VK_NULL_HANDLE) {
        break;
      }
    }

    if (gpu == VK_NULL_HANDLE) {
      throw std::runtime_error("no suitable discrete AMD GPU found");
    }

    VkPhysicalDevice16BitStorageFeatures storage16{};
    storage16.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES;
    VkPhysicalDeviceShaderFloat16Int8Features float16{};
    float16.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES;
    VkPhysicalDeviceCooperativeMatrixFeaturesKHR coop{};
    coop.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR;
    storage16.pNext = &float16;
    float16.pNext = &coop;

    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &storage16;
    vkGetPhysicalDeviceFeatures2(gpu, &features2);

    std::cout << "storageBuffer16BitAccess: " << storage16.storageBuffer16BitAccess << "\n";
    std::cout << "shaderFloat16: " << float16.shaderFloat16 << "\n";
    std::cout << "cooperativeMatrix: " << coop.cooperativeMatrix << "\n";

    if (!storage16.storageBuffer16BitAccess || !float16.shaderFloat16 || !coop.cooperativeMatrix) {
      throw std::runtime_error("required Vulkan features are not enabled on this device");
    }

    const char* device_extensions[] = {VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME};
    float queue_priority = 1.0f;
    VkDeviceQueueCreateInfo queue_info{};
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = queue_family_index;
    queue_info.queueCount = 1;
    queue_info.pQueuePriorities = &queue_priority;

    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.pNext = &features2;
    device_info.queueCreateInfoCount = 1;
    device_info.pQueueCreateInfos = &queue_info;
    device_info.enabledExtensionCount = 1;
    device_info.ppEnabledExtensionNames = device_extensions;

    VkDevice device = VK_NULL_HANDLE;
    check(vkCreateDevice(gpu, &device_info, nullptr, &device), "vkCreateDevice");

    VkQueue queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, queue_family_index, 0, &queue);

    Buffer a = createBuffer(gpu, device, kBufferBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    Buffer b = createBuffer(gpu, device, kBufferBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    Buffer c = createBuffer(gpu, device, kBufferBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);

    auto* a_data = reinterpret_cast<uint16_t*>(a.mapped);
    auto* b_data = reinterpret_cast<uint16_t*>(b.mapped);
    auto* c_data = reinterpret_cast<uint16_t*>(c.mapped);
    std::fill(a_data, a_data + kElemCount, static_cast<uint16_t>(0x3c00u));  // 1.0 in fp16
    std::fill(b_data, b_data + kElemCount, static_cast<uint16_t>(0x3c00u));  // 1.0 in fp16
    std::fill(c_data, c_data + kElemCount, static_cast<uint16_t>(0x0000u));

    VkDescriptorSetLayoutBinding bindings[3]{};
    for (uint32_t i = 0; i < 3; ++i) {
      bindings[i].binding = i;
      bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
      bindings[i].descriptorCount = 1;
      bindings[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    }

    VkDescriptorSetLayoutCreateInfo set_layout_info{};
    set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    set_layout_info.bindingCount = 3;
    set_layout_info.pBindings = bindings;

    VkDescriptorSetLayout set_layout = VK_NULL_HANDLE;
    check(vkCreateDescriptorSetLayout(device, &set_layout_info, nullptr, &set_layout),
          "vkCreateDescriptorSetLayout");

    VkPipelineLayoutCreateInfo pipeline_layout_info{};
    pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipeline_layout_info.setLayoutCount = 1;
    pipeline_layout_info.pSetLayouts = &set_layout;

    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    check(vkCreatePipelineLayout(device, &pipeline_layout_info, nullptr, &pipeline_layout),
          "vkCreatePipelineLayout");

    const auto shader = readSpv(
        resolveShaderPath(argc > 0 ? argv[0] : nullptr, "coopmat_fp16.spv").c_str());
    VkShaderModuleCreateInfo shader_info{};
    shader_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    shader_info.codeSize = shader.size() * sizeof(uint32_t);
    shader_info.pCode = shader.data();

    VkShaderModule module = VK_NULL_HANDLE;
    check(vkCreateShaderModule(device, &shader_info, nullptr, &module), "vkCreateShaderModule");

    VkPipelineShaderStageCreateInfo stage_info{};
    stage_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stage_info.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    stage_info.module = module;
    stage_info.pName = "main";

    VkComputePipelineCreateInfo pipeline_info{};
    pipeline_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    pipeline_info.stage = stage_info;
    pipeline_info.layout = pipeline_layout;

    VkPipeline pipeline = VK_NULL_HANDLE;
    check(vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &pipeline_info, nullptr, &pipeline),
          "vkCreateComputePipelines");

    VkDescriptorPoolSize pool_size{};
    pool_size.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    pool_size.descriptorCount = 3;

    VkDescriptorPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.maxSets = 1;
    pool_info.poolSizeCount = 1;
    pool_info.pPoolSizes = &pool_size;

    VkDescriptorPool pool = VK_NULL_HANDLE;
    check(vkCreateDescriptorPool(device, &pool_info, nullptr, &pool), "vkCreateDescriptorPool");

    VkDescriptorSetAllocateInfo set_alloc_info{};
    set_alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    set_alloc_info.descriptorPool = pool;
    set_alloc_info.descriptorSetCount = 1;
    set_alloc_info.pSetLayouts = &set_layout;

    VkDescriptorSet descriptor_set = VK_NULL_HANDLE;
    check(vkAllocateDescriptorSets(device, &set_alloc_info, &descriptor_set), "vkAllocateDescriptorSets");

    VkDescriptorBufferInfo buffer_infos[3]{};
    buffer_infos[0] = {a.buffer, 0, kBufferBytes};
    buffer_infos[1] = {b.buffer, 0, kBufferBytes};
    buffer_infos[2] = {c.buffer, 0, kBufferBytes};

    VkWriteDescriptorSet writes[3]{};
    for (uint32_t i = 0; i < 3; ++i) {
      writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
      writes[i].dstSet = descriptor_set;
      writes[i].dstBinding = i;
      writes[i].descriptorCount = 1;
      writes[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
      writes[i].pBufferInfo = &buffer_infos[i];
    }
    vkUpdateDescriptorSets(device, 3, writes, 0, nullptr);

    VkCommandPoolCreateInfo cmd_pool_info{};
    cmd_pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cmd_pool_info.queueFamilyIndex = queue_family_index;

    VkCommandPool cmd_pool = VK_NULL_HANDLE;
    check(vkCreateCommandPool(device, &cmd_pool_info, nullptr, &cmd_pool), "vkCreateCommandPool");

    VkCommandBufferAllocateInfo cmd_alloc_info{};
    cmd_alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmd_alloc_info.commandPool = cmd_pool;
    cmd_alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmd_alloc_info.commandBufferCount = 1;

    VkCommandBuffer cmd = VK_NULL_HANDLE;
    check(vkAllocateCommandBuffers(device, &cmd_alloc_info, &cmd), "vkAllocateCommandBuffers");

    VkCommandBufferBeginInfo begin_info{};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    check(vkBeginCommandBuffer(cmd, &begin_info), "vkBeginCommandBuffer");
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_layout, 0, 1,
                            &descriptor_set, 0, nullptr);
    vkCmdDispatch(cmd, 1, 1, 1);
    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");

    VkSubmitInfo submit_info{};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &cmd;
    check(vkQueueSubmit(queue, 1, &submit_info, VK_NULL_HANDLE), "vkQueueSubmit");
    check(vkQueueWaitIdle(queue), "vkQueueWaitIdle");

    const float sample = halfToFloat(c_data[0]);
    std::cout << "result_half_bits: 0x" << std::hex << c_data[0] << std::dec << "\n";
    std::cout << "result_float: " << sample << "\n";

    size_t matches = 0;
    for (size_t i = 0; i < kElemCount; ++i) {
      if (c_data[i] == static_cast<uint16_t>(0x4c00u)) {  // 16.0 in fp16
        ++matches;
      }
    }
    std::cout << "elements_equal_16: " << matches << "/" << kElemCount << "\n";

    vkDestroyCommandPool(device, cmd_pool, nullptr);
    vkDestroyDescriptorPool(device, pool, nullptr);
    vkDestroyPipeline(device, pipeline, nullptr);
    vkDestroyShaderModule(device, module, nullptr);
    vkDestroyPipelineLayout(device, pipeline_layout, nullptr);
    vkDestroyDescriptorSetLayout(device, set_layout, nullptr);

    vkUnmapMemory(device, a.memory);
    vkUnmapMemory(device, b.memory);
    vkUnmapMemory(device, c.memory);
    vkDestroyBuffer(device, a.buffer, nullptr);
    vkDestroyBuffer(device, b.buffer, nullptr);
    vkDestroyBuffer(device, c.buffer, nullptr);
    vkFreeMemory(device, a.memory, nullptr);
    vkFreeMemory(device, b.memory, nullptr);
    vkFreeMemory(device, c.memory, nullptr);

    vkDestroyDevice(device, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
  } catch (const std::exception& ex) {
    std::cerr << "error: " << ex.what() << "\n";
    return 1;
  }
}
