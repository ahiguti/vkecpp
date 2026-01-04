#ifndef VKE_DEVICE_HPP
#define VKE_DEVICE_HPP

#include <vkecpp/vke_instance.hpp>
#include <vkecpp/vke_surface.hpp>
#include <set>

struct vke_device : private noncopyable {
  struct handle : private noncopyable {
    ~handle();
    VkDevice m_device = VK_NULL_HANDLE;
  };
  struct builder {
    std::set<std::string> m_extensions = {
      VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    };
    std::string m_device_name = { }; // 正規表現パターン (空文字列は全てにマッチ)
    VkPhysicalDeviceFeatures m_features = {
      .robustBufferAccess = VK_FALSE,
    };
    VkPhysicalDeviceVulkan11Features m_features_11 = {
      .shaderDrawParameters = VK_TRUE,
    };
    VkPhysicalDeviceVulkan12Features m_features_12 = {
      .bufferDeviceAddress = VK_TRUE,
    };
    VkPhysicalDeviceVulkan13Features m_features_13 = {
      .synchronization2 = VK_TRUE,
      .dynamicRendering = VK_TRUE,
    };
    std::vector<VkPresentModeKHR> m_required_present_modes = {
      VK_PRESENT_MODE_FIFO_KHR,
      #if defined(VKE_TARGET_IOS)
      #elif defined(VKE_TARGET_MACOS)
      VK_PRESENT_MODE_IMMEDIATE_KHR,
      #elif defined(VKE_TARGET_ANDROID)
      // VK_PRESENT_MODE_MAILBOX_KHR,
      // VK_PRESENT_MODE_IMMEDIATE_KHR,
      #elif defined(VKE_TARGET_LINUX)
      VK_PRESENT_MODE_IMMEDIATE_KHR,
      #else
      VK_PRESENT_MODE_MAILBOX_KHR,
      VK_PRESENT_MODE_IMMEDIATE_KHR,
      #endif
    };
    // 各用途のキューをいくつ確保するか。可能なら用途ごとに異なるキューを
    // 確保するが、そうでない場合もデバイス作成は成功する。用途ごとの数が
    // 確保できない場合もデバイス作成は成功する。_distinctがtrueのときは
    // 可能なら_countの数だけの異なるキューを確保し、そうでないときは同一の
    // キューを共有する(_count値は2以上であっても1と同じ意味になる)。
    // TODO: 適切なキュー選択方法を検討
    uint32_t m_graphics_queue_count = 1;
    bool m_graphics_queue_distinct = false;
    uint32_t m_compute_queue_count = 0;
    bool m_compute_queue_distinct = false;
    uint32_t m_transfer_queue_count = 0;
    bool m_transfer_queue_distinct = false;
  };
  struct queue {
    VkQueue m_queue = VK_NULL_HANDLE;
    uint32_t m_family_index = static_cast<uint32_t>(-1);
    uint32_t m_queue_index = static_cast<uint32_t>(-1);
  };
  vke_device(vke_instance_ptr const& instance,
    vke_surface_ptr const& surface, builder const& b);
  ~vke_device();
  vke_instance_ptr const dep_instance = { };
  VkDevice get() const { return m_device.m_device; }
  void wait_idle() const;
  VkPhysicalDevice get_phy() const { return m_phy; }
  queue const& get_graphics_queue() const { return m_graphics_queue; }
  queue const& get_transfer_queue() const { return m_transfer_queue; }
  queue const& get_compute_queue() const { return m_compute_queue; }
  queue const& get_present_queue() const { return m_present_queue; }
  VkPhysicalDeviceProperties const& get_phy_properties() const {
    return m_phy_props;
  }
  std::vector<VkQueueFamilyProperties> const&
  get_queue_family_properties() const {
    return m_queue_family_props;
  }
  std::vector<queue> const& get_queues() const {
    return m_queues;
  }
  bool is_dynamic_rendering_enabled() const {
    return m_dynamic_rendering_enabled;
  }
private:
  static bool is_device_suitable(VkPhysicalDevice phy, VkSurfaceKHR surface,
    builder const& b, VkPhysicalDeviceProperties& phy_props_r,
    std::vector<VkQueueFamilyProperties>& queue_family_props_r,
    uint32_t& present_family_index_r);
  builder m_b = { };
  VkPhysicalDevice m_phy = VK_NULL_HANDLE;
  handle m_device = { };
  VkPhysicalDeviceProperties m_phy_props = { };
  std::vector<VkQueueFamilyProperties> m_queue_family_props = { };
  uint32_t m_present_family_index = -1;
  std::vector<queue> m_queues = { };
  queue m_graphics_queue = { };
  queue m_transfer_queue = { };
  queue m_compute_queue = { };
  queue m_present_queue = { };
  bool m_dynamic_rendering_enabled = false;
};
typedef std::shared_ptr<vke_device> vke_device_ptr;

VkDeviceSize vke_device_align_uniform_buffer(
  vke_device_ptr const& device, VkDeviceSize sz);

#endif
