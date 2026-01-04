#ifndef VKE_SWAPCHAIN_HPP
#define VKE_SWAPCHAIN_HPP

#include <vkecpp/vke_semaphore.hpp>
#include <vkecpp/vke_image_view.hpp>

struct vke_allocator;
typedef std::shared_ptr<vke_allocator> vke_allocator_ptr;

struct vke_swapchain;
typedef std::shared_ptr<vke_swapchain> vke_swapchain_ptr;

struct vke_swapchain : private noncopyable {
  struct handle : private noncopyable {
    handle(vke_device_ptr const& device);
    ~handle();
    vke_device_ptr const dep_device = { };
    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
  };
  struct builder {
    VkSurfaceFormatKHR m_format = {
      // VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
      VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
    };
    VkPresentModeKHR m_present_mode =
      // VK_PRESENT_MODE_FIFO_KHR; // VSYNC待ち
      #if defined(VKE_TARGET_IOS) || defined(VKE_TARGET_ANDROID)
      VK_PRESENT_MODE_MAILBOX_KHR; // no-VSYNC
      #else
      VK_PRESENT_MODE_IMMEDIATE_KHR; // no-VSYNC
      #endif
    uint32_t m_min_image_count = 3;
      // 2枚にすると排他フルスクリーンのときに性能低下がみられる。
      // Nsightで見るとフレーム毎にoccupancyが落ち込んでいる。
    bool m_fullscreen = false;
    VkImageUsageFlags m_usage_flags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
      // 転送元にするなら VK_IMAGE_USAGE_TRANSFER_SRC_BIT 追加
  };
  vke_swapchain(vke_device_ptr const& device, vke_surface_ptr const& surface,
    builder const& b, vke_swapchain_ptr const& old_swapchain = nullptr);
  vke_surface_ptr const dep_surface = { };
  VkSwapchainKHR get() const {
    return m_swapchain.m_swapchain;
  }
  vke_device_ptr get_device() const {
    return m_swapchain.dep_device;
  }
  VkFormat get_format() const {
    return m_format;
  }
  VkExtent2D const& get_extent() const {
    return m_extent;
  }
  std::vector<VkImage> const& get_images() const {
    return m_images;
  }
  uint32_t get_min_image_count() const {
    return m_min_image_count;
  }
  uint32_t get_image_count() const {
    return static_cast<uint32_t>(m_images.size());
  }
private:
  builder m_b = { };
  handle m_swapchain;
  VkFormat m_format = VK_FORMAT_UNDEFINED;
  VkExtent2D m_extent = { };
  uint32_t m_min_image_count = 0;
  std::vector<VkImage> m_images = { };
  struct swapchain_support {
    VkSurfaceCapabilitiesKHR capabilities = { };
    std::vector<VkSurfaceFormatKHR> formats = { };
    std::vector<VkPresentModeKHR> present_modes = { };
  };
  static swapchain_support query_swapchain_support(
    vke_device_ptr const& device, vke_surface_ptr const& surface);
  static VkSurfaceFormatKHR choose_swapchain_format(
    std::vector<VkSurfaceFormatKHR> const& formats,
    VkSurfaceFormatKHR const& desired_format);
  static VkPresentModeKHR choose_swapchain_present_mode(
    std::vector<VkPresentModeKHR> const& present_modes,
    VkPresentModeKHR const& desired_present_mode);
  static VkExtent2D choose_swapchain_extent(
    VkSurfaceCapabilitiesKHR const& capabilities,
    VkExtent2D const& desired_extent);
};

/** swapchainが持つimageをラップする。これはvkDestroyImageで破棄してはならず、
 * swapchainが破棄されたときに破棄される。そのためdep_swapchainとして強参照を保持
 * する。*/
struct vke_image_swapchain : public vke_image_i {
  vke_image_swapchain(vke_swapchain_ptr const& dep_swapchain, size_t index);
  ~vke_image_swapchain();
  virtual VkImage get() const noexcept override {
    return m_image;
  }
  virtual VkFormat get_format() const noexcept override {
    return dep_swapchain->get_format();
  }
  virtual VkExtent3D get_extent() const noexcept override {
    return m_extent;
  }
  virtual vke_device_ptr get_dep_device() const noexcept override {
    return dep_swapchain->get_device();
  }
  virtual VkImageSubresourceRange const& get_subresource_range()
    const noexcept override {
    return m_subresource_range;
  }
  virtual state const& get_cur_state() const noexcept override {
    return m_state;
  }
  virtual state set_cur_state(state const& st) noexcept override;
  virtual void reset_cur_state(bool keep_contents) noexcept override
    { reset_cur_state_impl(keep_contents); }
  vke_swapchain_ptr const dep_swapchain;
private:
  void reset_cur_state_impl(bool keep_contents) noexcept;
  VkExtent3D m_extent = { };
  VkImage m_image = VK_NULL_HANDLE;
  VkImageSubresourceRange m_subresource_range = { };
  state m_state = { };
};

std::vector<vke_image_view_ptr>
vke_swapchain_get_image_views(vke_swapchain_ptr const& sc);

vke_image_view_ptr make_swapchain_depth_image_view(
  vke_swapchain_ptr const& sc, vke_allocator_ptr const& allocator,
  VkFormat depth_fmt);

VkResult vke_acquire_next_image(
  vke_swapchain_ptr const& swapchain, uint64_t timeout,
  vke_semaphore_ptr const& sem, vke_fence_ptr const& fence,
  uint32_t& swapchain_image_index);

struct vke_present_info {
  struct swapchain {
    swapchain(vke_swapchain_ptr const& sc, uint32_t index)
      : m_swapchain(sc), m_index(index) { }
    vke_swapchain_ptr m_swapchain = { };
    uint32_t m_index = 0;
  };
  void clear();
  std::vector<swapchain> m_swapchains = { };
  std::vector<vke_semaphore_ptr> m_wait_semaphores = { };
};

VkResult vke_queue_present(vke_device_ptr const& dev,
  vke_present_info const& presentinfo);

#endif
