#include <vkecpp/vke_device.hpp>
#include <regex>

VkDeviceSize vke_device_align_uniform_buffer(
  vke_device_ptr const& device, VkDeviceSize sz)
{
  VkDeviceSize const min_align =
    device->get_phy_properties().limits.minUniformBufferOffsetAlignment;
  return vke_align(sz, min_align);
}

vke_device::handle::~handle()
{
  if (m_device != VK_NULL_HANDLE) {
    vkDestroyDevice(m_device, nullptr);
    m_device = VK_NULL_HANDLE;
  }
}

static std::string
vke_queue_flags_to_string(VkQueueFlags flags)
{
  std::string s;
  if ((flags & VK_QUEUE_GRAPHICS_BIT) != 0) { s += "graphics,"; }
  if ((flags & VK_QUEUE_COMPUTE_BIT) != 0) { s += "compute,"; }
  if ((flags & VK_QUEUE_TRANSFER_BIT) != 0) { s += "transfer,"; }
  if ((flags & VK_QUEUE_SPARSE_BINDING_BIT) != 0) { s += "sparse,"; }
  if ((flags & VK_QUEUE_PROTECTED_BIT) != 0) { s += "protected,"; }
  if ((flags & VK_QUEUE_VIDEO_DECODE_BIT_KHR) != 0) { s += "video_decode,"; }
  if ((flags & VK_QUEUE_VIDEO_ENCODE_BIT_KHR) != 0) { s += "video_encode,"; }
  if ((flags & VK_QUEUE_OPTICAL_FLOW_BIT_NV) != 0) { s += "optical_flow,"; }
  if (s.empty()) {
    s = "none";
  } else {
    s.pop_back();
  }
  return s;
}

bool
vke_device::is_device_suitable(VkPhysicalDevice phy, VkSurfaceKHR surface,
  builder const& b, VkPhysicalDeviceProperties& phy_props_r,
  std::vector<VkQueueFamilyProperties>& queue_family_props_r,
  uint32_t& present_family_index_r)
{
  phy_props_r = { };
  queue_family_props_r.clear();
  present_family_index_r = -1;
  auto const& required_extensions = b.m_extensions;
  VkQueueFlags required_queue_mask = 0;
  if (b.m_graphics_queue_count > 0) {
    required_queue_mask |= VK_QUEUE_GRAPHICS_BIT;
  }
  if (b.m_compute_queue_count > 0) {
    required_queue_mask |= VK_QUEUE_COMPUTE_BIT;
  }
  if (b.m_transfer_queue_count > 0) {
    required_queue_mask |= VK_QUEUE_TRANSFER_BIT;
  }
  VkPhysicalDeviceProperties props = { };
  vkGetPhysicalDeviceProperties(phy, &props);
  std::string name = std::string(props.deviceName);
  VKE_LOG_INFO("checking physical device: ", name);
  // 拡張のサポートを確認
  uint32_t ext_count = 0;
  VKE_CHECK_VK(vkEnumerateDeviceExtensionProperties(phy, nullptr, &ext_count,
    nullptr));
  std::vector<VkExtensionProperties> extprops(ext_count);
  VKE_CHECK_VK(vkEnumerateDeviceExtensionProperties(phy, nullptr, &ext_count,
    extprops.data()));
  for (auto const& reqext: required_extensions) {
    if (std::find_if(extprops.begin(), extprops.end(),
      [&reqext](VkExtensionProperties const& e) {
        return std::string(e.extensionName) == reqext;
      }) == extprops.end()) {
      VKE_LOG_INFO("physical device [", name,
        "] does not support required extension: ", reqext);
      return false; // 拡張機能がサポートされていない
    }
  }
  phy_props_r = props;
  // キューのファミリを取得
  uint32_t queue_family_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(phy, &queue_family_count, nullptr);
  VKE_VERIFY(queue_family_count > 0, "no queue families found", 0);
  queue_family_props_r.resize(queue_family_count);
  vkGetPhysicalDeviceQueueFamilyProperties(phy, &queue_family_count,
    queue_family_props_r.data());
  VkQueueFlags supported_mask = 0;
  bool has_present = false;
  for (uint32_t i = 0; i < queue_family_count; ++i) {
    VkQueueFamilyProperties const& qfp = queue_family_props_r[i];
    VKE_LOG_INFO("queue family [", i , "] count=", qfp.queueCount, " flags=",
      std::hex, qfp.queueFlags, vke_queue_flags_to_string(qfp.queueFlags));
    supported_mask |= qfp.queueFlags;
    if (surface != VK_NULL_HANDLE) {
      VkBool32 present_support = VK_FALSE;
      VKE_CHECK_VK(vkGetPhysicalDeviceSurfaceSupportKHR(phy, i, surface,
        &present_support));
      if (present_support && b.m_graphics_queue_count > 0) {
        if (!has_present) {
          present_family_index_r = i;
          has_present = true;
        }
      }
    }
  }
  if ((required_queue_mask & supported_mask) != required_queue_mask) {
    VKE_LOG_INFO("physical device [", name,
      "] does not support required queue flags: ", required_queue_mask);
    return false;
  }
  if ((required_queue_mask & VK_QUEUE_GRAPHICS_BIT) != 0 && !has_present) {
    VKE_LOG_INFO("physical device [", name,
      "] does not support presentation for graphics queue");
    return false;
  }

  {
    // present modeのサポートを確認
    // TODO: 必要？
    std::vector<VkPresentModeKHR> present_modes;
    uint32_t present_mode_count = 0;
    VKE_CHECK_VK(vkGetPhysicalDeviceSurfacePresentModesKHR(
      phy, surface, &present_mode_count, nullptr));
    if (present_mode_count > 0) {
      present_modes.resize(present_mode_count);
      VKE_CHECK_VK(vkGetPhysicalDeviceSurfacePresentModesKHR(
        phy, surface, &present_mode_count,
        present_modes.data()));
    }
    for (auto const& req_mode: b.m_required_present_modes) {
      if (std::find(present_modes.begin(), present_modes.end(), req_mode)
        == present_modes.end()) {
        VKE_LOG_INFO("physical device [", name,
          "] does not support required present mode: ", req_mode);
        return false; // プレゼンテーションモードがサポートされていない
      }
    }
  }

  {
    // デバグ用 surface format確認
    uint32_t cnt = 0;
    VKE_CHECK_VK(vkGetPhysicalDeviceSurfaceFormatsKHR(phy, surface, &cnt,
      nullptr));
    std::vector<VkSurfaceFormatKHR> fmts(cnt);
    VKE_CHECK_VK(vkGetPhysicalDeviceSurfaceFormatsKHR(phy, surface, &cnt,
      fmts.data()));
    VKE_LOG_INFO("physical device [", name, "] fmt cnt=", cnt);
    for (auto const& fmt: fmts) {
      VKE_LOG_INFO("  format=", fmt.format, " colorspace=", fmt.colorSpace);
    }
  }

  /* TODO: m_features等の確認。超絶面倒。*/
  /* 現状m_features等の要求をphyが満たすかどうかを確認していないので、
   * vkCreateDeviceで失敗する可能性がある。複数のphyについてvkCreateDevice
   * を試行するのはよくないようなので、現状では使用するphyをm_device_name
   * で指定するしかない。*/
  return true;
}

vke_device::vke_device(vke_instance_ptr const& instance,
  vke_surface_ptr const& surface, builder const& b)
  : dep_instance(instance), m_b(b)
{
  uint32_t device_num = 0;
  VKE_CHECK_VK(vkEnumeratePhysicalDevices(instance->get(), &device_num,
    nullptr));
  VKE_VERIFY(device_num > 0, "no physical devices found", 0);
  VKE_LOG_INFO("available physical device count: ", device_num);
  std::vector<VkPhysicalDevice> devices(device_num);
  VKE_CHECK_VK(vkEnumeratePhysicalDevices(instance->get(), &device_num,
    devices.data()));
  for (auto const& dev: devices) {
    VkPhysicalDeviceProperties props = { };
    vkGetPhysicalDeviceProperties(dev, &props);
    VKE_LOG_INFO("physical device: ", props.deviceName);
  }
  VkPhysicalDevice selected_device = VK_NULL_HANDLE;
  for (auto const& dev: devices) {
    VkPhysicalDeviceProperties props = { };
    vkGetPhysicalDeviceProperties(dev, &props);
    VKE_LOG_INFO("trying physical device: ", props.deviceName);
    if (m_b.m_device_name != "") {
      // m_device_nameが指定されたとき、その正規表現パターンにマッチする
      // デバイスだけが選択される。
      try {
        std::regex pattern(m_b.m_device_name);
        if (!std::regex_search(std::string(props.deviceName), pattern)) {
          VKE_LOG_INFO("filter regex: ", m_b.m_device_name);
          continue; // skip
        }
      } catch (std::regex_error const& e) {
        VKE_LOG_INFO("invalid regex pattern: ", m_b.m_device_name,
          " error: ", e.what());
        continue; // skip
      }
    }
    if (is_device_suitable(dev, surface->get(), m_b, m_phy_props,
      m_queue_family_props, m_present_family_index)) {
      selected_device = dev;
      break;
    }
  }
  VKE_VERIFY(selected_device != VK_NULL_HANDLE,
    "no suitable physical device found", 0);
  m_phy = selected_device;
  std::vector<queue> queues;
  std::vector<uint32_t> qf_cnt(m_queue_family_props.size());
    // 各キューのファミリごとに、何個のキューを確保するか。
  auto require_queue = [&](VkQueueFlags qmask, bool distinct) {
    if (distinct) {
      for (uint32_t i = 0; i < m_queue_family_props.size(); ++i) {
        if ((m_queue_family_props[i].queueFlags & qmask) != 0 &&
          m_queue_family_props[i].queueCount > qf_cnt[i]) {
          queue q = { };
          q.m_family_index = i;
          q.m_queue_index = qf_cnt[i]++;
          queues.push_back(std::move(q));
          return;
        }
      }
    }
    for (uint32_t i = 0; i < m_queue_family_props.size(); ++i) {
      if ((m_queue_family_props[i].queueFlags & qmask) != 0) {
        queue q = { };
        q.m_family_index = i;
        q.m_queue_index = 0;
        qf_cnt[i] = std::max(qf_cnt[i], 1u);
        queues.push_back(std::move(q));
        return;
      }
    }
    VKE_ASSERT(false);
  };
  for (uint32_t i = 0; i < b.m_graphics_queue_count; ++i) {
    require_queue(VK_QUEUE_GRAPHICS_BIT, b.m_graphics_queue_distinct);
  }
  for (uint32_t i = 0; i < b.m_compute_queue_count; ++i) {
    require_queue(VK_QUEUE_COMPUTE_BIT, b.m_compute_queue_distinct);
  }
  for (uint32_t i = 0; i < b.m_transfer_queue_count; ++i) {
    require_queue(VK_QUEUE_TRANSFER_BIT, b.m_transfer_queue_distinct);
  }
  if (m_present_family_index != static_cast<uint32_t>(-1)) {
    // プレゼンテーション用のキューが必要
    bool found = false;
    for (auto const& q: queues) {
      if (q.m_family_index == m_present_family_index) {
        found = true;
        break;
      }
    }
    // プレゼンテーション用のキューがまだ確保されていないので確保する
    if (!found) {
      queues.push_back({
        .m_family_index = m_present_family_index,
        .m_queue_index = 0,
      });
      qf_cnt[m_present_family_index] = 1;
    }
  }
  std::vector<VkDeviceQueueCreateInfo> qciarr;
  uint32_t max_qf_cnt = 0;
  for (auto const& qf: qf_cnt) {
    if (qf > max_qf_cnt) {
      max_qf_cnt = qf;
    }
  }
  std::vector<float> qci_priorities(max_qf_cnt, 1.0f);
  {
    for (uint32_t i = 0; i < m_queue_family_props.size(); ++i) {
      if (qf_cnt[i] == 0) {
        continue; // このファミリはキューを確保しない
      }
      qciarr.push_back({
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = i,
        .queueCount = qf_cnt[i],
        .pQueuePriorities = qci_priorities.data(),
      });
    }
  }
  VkPhysicalDeviceFeatures2 features2 = { };
  VkPhysicalDeviceDynamicRenderingFeaturesKHR features_dynamic_rendering = { };
  void **ppNext = nullptr;
  {
    // features2
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = nullptr;
    features2.features = m_b.m_features;
    ppNext = &features2.pNext;
    // features_11
    *ppNext = &m_b.m_features_11;
    m_b.m_features_11.sType =
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
    ppNext = &m_b.m_features_11.pNext;
    // features_12
    *ppNext = &m_b.m_features_12;
    m_b.m_features_12.sType =
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    m_b.m_features_12.pNext = nullptr;
    ppNext = &m_b.m_features_12.pNext;
    if (dep_instance->get_builder().m_application_info.apiVersion >=
      VK_API_VERSION_1_3) {
      // features_13
      *ppNext = &m_b.m_features_13;
      m_b.m_features_13.sType =
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
      m_b.m_features_13.pNext = nullptr;
      ppNext = &m_b.m_features_13.pNext;
      m_dynamic_rendering_enabled = true;
    } else {
      if (m_b.m_extensions.count(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)) {
        features_dynamic_rendering.sType =
          VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;
        features_dynamic_rendering.dynamicRendering = VK_TRUE;
        *ppNext = &features_dynamic_rendering;
        ppNext = &features_dynamic_rendering.pNext;
        m_dynamic_rendering_enabled = true;
      }
    }
  }
  std::vector<const char*> extensions;
  for (auto const& ext: m_b.m_extensions) {
    extensions.push_back(ext.c_str());
  }
  #ifdef VKE_TARGET_MACOS
  VKE_LOG_INFO("target_macos: enable portability_subset");
  extensions.push_back(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
    // macOSではMoltenVKをportability subsetとしてロードするのでこれが必要
    // iOSでは直接MoltenVKをリンクするので不要
  #endif
  #if _WIN32
  VKE_LOG_INFO("target_win32: enable full_screen_exclusive");
  extensions.push_back(VK_EXT_FULL_SCREEN_EXCLUSIVE_EXTENSION_NAME);
    // 排他フルスクリーンモードを使えるようにするために必要
  #endif
  VkDeviceCreateInfo dci = {
    .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
    .pNext = &features2,
    .queueCreateInfoCount = static_cast<uint32_t>(qciarr.size()),
    .pQueueCreateInfos = qciarr.data(),
    .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
    .ppEnabledExtensionNames = extensions.data(),
  };
  VKE_CHECK_VK(vkCreateDevice(m_phy, &dci, nullptr, &m_device.m_device));
  for (auto const& q: queues) {
    VkQueue dq = { };
    vkGetDeviceQueue(m_device.m_device, q.m_family_index, q.m_queue_index,
      &dq);
    m_queues.push_back({
      .m_queue = dq,
      .m_family_index = q.m_family_index,
      .m_queue_index = q.m_queue_index,
    });
  }
  auto find_queue = [&](VkQueueFlags qmask) {
    for (auto const& q: m_queues) {
      if ((m_queue_family_props[q.m_family_index].queueFlags & qmask) != 0) {
        return q;
      }
    }
    return queue { };
  };
  m_graphics_queue = find_queue(VK_QUEUE_GRAPHICS_BIT);
  m_transfer_queue = find_queue(VK_QUEUE_TRANSFER_BIT);
  m_compute_queue = find_queue(VK_QUEUE_COMPUTE_BIT);
  if (m_present_family_index != static_cast<uint32_t>(-1)) {
    m_present_queue = m_queues[m_present_family_index];
  }
}

vke_device::~vke_device()
{
  wait_idle();
}

void
vke_device::wait_idle() const
{
  /* デバイスが使用中でなくなるのを待つ。*/
  if (m_device.m_device) {
    vkDeviceWaitIdle(m_device.m_device);
    VKE_LOG_INFO("vke_device: wait idle");
  }
}
