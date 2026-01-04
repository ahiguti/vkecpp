#include <vkecpp/vke_swapchain.hpp>
#include <vkecpp/vke_allocator.hpp>

#include <algorithm>

vke_swapchain::swapchain_support
vke_swapchain::query_swapchain_support(
  vke_device_ptr const& device, vke_surface_ptr const& surface)
{
  swapchain_support support = { };
  VKE_CHECK_VK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
    device->get_phy(), surface->get(), &support.capabilities));
  uint32_t format_count = 0;
  VKE_CHECK_VK(vkGetPhysicalDeviceSurfaceFormatsKHR(
    device->get_phy(), surface->get(), &format_count, nullptr));
  if (format_count > 0) {
    support.formats.resize(format_count);
    VKE_CHECK_VK(vkGetPhysicalDeviceSurfaceFormatsKHR(
      device->get_phy(), surface->get(), &format_count,
      support.formats.data()));
  }
  uint32_t present_mode_count = 0;
  VKE_CHECK_VK(vkGetPhysicalDeviceSurfacePresentModesKHR(
    device->get_phy(), surface->get(), &present_mode_count, nullptr));
  if (present_mode_count > 0) {
    support.present_modes.resize(present_mode_count);
    VKE_CHECK_VK(vkGetPhysicalDeviceSurfacePresentModesKHR(
      device->get_phy(), surface->get(), &present_mode_count,
      support.present_modes.data()));
  }
  return support;
}

VkSurfaceFormatKHR
vke_swapchain::choose_swapchain_format(
  std::vector<VkSurfaceFormatKHR> const& formats,
  VkSurfaceFormatKHR const& desired_format)
{
  for (auto const& format : formats) {
    if (format.format == desired_format.format &&
        format.colorSpace == desired_format.colorSpace) {
      return format;
    }
  }
  // 最適なものが見つからなかったので最初のものを選択
  return formats[0];
}

VkPresentModeKHR
vke_swapchain::choose_swapchain_present_mode(
  std::vector<VkPresentModeKHR> const& present_modes,
  VkPresentModeKHR const& desired_present_mode)
{
  for (auto const& mode : present_modes) {
    if (mode == desired_present_mode) {
      return mode;
    }
  }
  return VK_PRESENT_MODE_FIFO_KHR; // VSYNC待ち
}

VkExtent2D
vke_swapchain::choose_swapchain_extent(
  VkSurfaceCapabilitiesKHR const& capabilities,
  VkExtent2D const& desired_extent)
{
  if (capabilities.currentExtent.width != UINT32_MAX) {
    // 固定されたサイズ
    return capabilities.currentExtent;
  } else {
    // 可変サイズ
    VkExtent2D extent = desired_extent;
    extent.width = std::clamp(extent.width,
      capabilities.minImageExtent.width,
      capabilities.maxImageExtent.width);
    extent.height = std::clamp(extent.height,
      capabilities.minImageExtent.height,
      capabilities.maxImageExtent.height);
    return extent;
  }
}

vke_swapchain::handle::handle(vke_device_ptr const& device)
  : dep_device(device)
{
}

vke_swapchain::handle::~handle()
{
  if (m_swapchain != VK_NULL_HANDLE) {
    VKE_LOG_DEBUG("~vke_swapchain::handle VkSwapchainKHR=", m_swapchain);
    vkDestroySwapchainKHR(dep_device->get(), m_swapchain, nullptr);
  }
}

vke_swapchain::vke_swapchain(vke_device_ptr const& device,
  vke_surface_ptr const& surface, builder const& b,
  vke_swapchain_ptr const& old_swapchain)
  : dep_surface(surface), m_b(b), m_swapchain(device)
{
  swapchain_support const support = query_swapchain_support(device, surface);
  VKE_VERIFY(!support.formats.empty(), "no surface formats found", 0);
  VkPresentModeKHR const present_mode =
    choose_swapchain_present_mode(support.present_modes, b.m_present_mode);
  VKE_LOG_INFO("swapchain present_mode", present_mode);
  VkSurfaceFormatKHR const format =
    choose_swapchain_format(support.formats, b.m_format);
  m_format = format.format;
  VkExtent2D extent =
    choose_swapchain_extent(support.capabilities, surface->query_extent());
  VKE_LOG_INFO("swapchain extent", extent.width, extent.height);
  m_extent = extent;
  m_min_image_count = std::max(
    support.capabilities.minImageCount + 1, b.m_min_image_count);
  if (support.capabilities.maxImageCount > 0 &&
    m_min_image_count > support.capabilities.maxImageCount) {
    m_min_image_count = support.capabilities.maxImageCount;
  }
  VkSurfaceTransformFlagBitsKHR pre_transform = { };
  {
    pre_transform = support.capabilities.currentTransform;
    VKE_LOG_INFO("current transform: ", static_cast<uint32_t>(pre_transform),
      extent.width, extent.height);
    pre_transform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
      // androidでデバイスを回転させたときに描画の向きを回転させるには、
      // pre_transformをIDENTITYに固定する。ただしこのようにすると
      // VK_SUBOPTIMAL_KHRが出る。
    VKE_LOG_INFO("pre transform: ", static_cast<uint32_t>(pre_transform));
  }
  VkCompositeAlphaFlagBitsKHR composite_alpha =
    VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  {
    auto cands = {
      VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
      VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
      VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
      VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR
    };
    for (auto cand : cands) {
      VKE_LOG_DEBUG("composite_alpha cand=", cand);
      if ((cand & support.capabilities.supportedCompositeAlpha) != 0) {
        composite_alpha = cand;
        break;
      }
    }
    VKE_LOG_INFO("composite_alpha", composite_alpha);
    VKE_VERIFY(composite_alpha != 0, "composite_alpha", 0);
  }
  VkSwapchainCreateInfoKHR ci = { };
  ci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  ci.surface = surface->get();
  ci.minImageCount = m_min_image_count;
  ci.imageFormat = format.format;
  ci.imageColorSpace = format.colorSpace;
  ci.imageExtent = extent;
  ci.preTransform = pre_transform;
  ci.imageArrayLayers = 1;
  ci.imageUsage = m_b.m_usage_flags;
  vke_device::queue queues[] = {
    device->get_graphics_queue(),
    device->get_present_queue(),
  };
  uint32_t queue_family_indices[] = {
    queues[0].m_family_index,
    queues[1].m_family_index,
  };
  if (queue_family_indices[0] == queue_family_indices[1]) {
    // 同じキューで処理する場合
    ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.queueFamilyIndexCount = 0;
  } else {
    // 異なるキューで処理する場合
    ci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    ci.queueFamilyIndexCount = 2;
    ci.pQueueFamilyIndices = queue_family_indices;
  }
  ci.preTransform = pre_transform;
  ci.compositeAlpha = composite_alpha;
  ci.presentMode = present_mode;
  ci.clipped = VK_TRUE; // 画面外の部分はクリップする
  ci.oldSwapchain = old_swapchain
    ? old_swapchain->m_swapchain.m_swapchain : VK_NULL_HANDLE;
  #ifdef VKE_TARGET_WINDOWS
  void **ppNext = const_cast<void **>(&ci.pNext);
  VkSurfaceFullScreenExclusiveInfoEXT exclusive_info = { };
  VkSurfaceFullScreenExclusiveWin32InfoEXT exclusive_info_win32 = { };
  if (b.m_fullscreen) {
    // フルスクリーンに入るときは、排他フルスクリーンモードを使えるようにする
    *ppNext = &exclusive_info;
    ppNext = &exclusive_info.pNext;
    exclusive_info.sType =
      VK_STRUCTURE_TYPE_SURFACE_FULL_SCREEN_EXCLUSIVE_INFO_EXT;
    exclusive_info.fullScreenExclusive =
      VK_FULL_SCREEN_EXCLUSIVE_APPLICATION_CONTROLLED_EXT;
    *ppNext = &exclusive_info_win32;
    ppNext = const_cast<void **>(&exclusive_info_win32.pNext);
    exclusive_info_win32.sType =
      VK_STRUCTURE_TYPE_SURFACE_FULL_SCREEN_EXCLUSIVE_WIN32_INFO_EXT;
    exclusive_info_win32.hmonitor = dep_surface->get_monitor();
    exclusive_info_win32.pNext = nullptr;
  }
  #endif
  // swapchain作成
  VKE_CHECK_VK(vkCreateSwapchainKHR(device->get(), &ci, nullptr,
    &m_swapchain.m_swapchain));
  VKE_LOG_DEBUG("vke_swapchain VkSwapchainKHR=", m_swapchain.m_swapchain,
    " extent=", m_extent.width, ", ", m_extent.height);
  // swapchainのイメージを取得
  uint32_t sci_cnt = 0;
  VKE_CHECK_VK(vkGetSwapchainImagesKHR(device->get(),
    m_swapchain.m_swapchain, &sci_cnt, nullptr));
  VKE_VERIFY(sci_cnt > 0, "no swapchain images found", 0);
  m_images.resize(sci_cnt);
  VKE_CHECK_VK(vkGetSwapchainImagesKHR(device->get(),
    m_swapchain.m_swapchain, &sci_cnt, m_images.data()));
  VKE_LOG_INFO("vkGetSwapchainImagesKHR", sci_cnt);
}

vke_image_swapchain::vke_image_swapchain(vke_swapchain_ptr const& dep_swapchain,
  size_t index)
  : dep_swapchain(dep_swapchain)
{
  VkExtent2D const extent2d = dep_swapchain->get_extent();
  m_extent = { extent2d.width, extent2d.height, 1 };
  m_image = dep_swapchain->get_images()[index];
  m_subresource_range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  m_subresource_range.baseMipLevel = 0;
  m_subresource_range.levelCount = 1;
  m_subresource_range.baseArrayLayer = 0;
  m_subresource_range.layerCount = 1;
}

vke_image_swapchain::~vke_image_swapchain()
{
  VKE_LOG_DEBUG("~vke_image_swapchain VkImage=", m_image);
}

vke_image_swapchain::state
vke_image_swapchain::set_cur_state(state const& st) noexcept
{
  state old_state = m_state;
  m_state = st;
  return old_state;
}

void
vke_image_swapchain::reset_cur_state_impl(bool keep_contents) noexcept
{
  m_state.m_stage_mask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
  if (!keep_contents) {
    m_state.m_access_mask = 0;
    m_state.m_layout = VK_IMAGE_LAYOUT_UNDEFINED;
  }
}

void
vke_present_info::clear()
{
  m_swapchains.clear();
  m_wait_semaphores.clear();
}

std::vector<vke_image_view_ptr>
vke_swapchain_get_image_views(vke_swapchain_ptr const& sc)
{
  std::vector<vke_image_view_ptr> views;
  VkFormat fmt = sc->get_format();
  size_t const n = sc->get_images().size();
  for (size_t i = 0; i < n; ++i) {
    vke_image_ptr img = std::make_shared<vke_image_swapchain>(sc, i);
    vke_image_view::builder vb = { };
    vb.ci.format = fmt;
    views.push_back(std::make_shared<vke_image_view>(img, std::move(vb)));
  }
  return views;
}

vke_image_view_ptr make_swapchain_depth_image_view(
  vke_swapchain_ptr const& sc, vke_allocator_ptr const& allocator,
  VkFormat depth_fmt)
{
  // swapchainへの描画の際に使うデプスバッファを作る
  VkExtent2D const extent = sc->get_extent();
  vke_image_allocated::builder ib = { };
  ib.ci_allocation.usage = VMA_MEMORY_USAGE_GPU_ONLY;
  ib.ci_image.imageType = VK_IMAGE_TYPE_2D;
  ib.ci_image.format = depth_fmt;
  ib.ci_image.extent = { extent.width, extent.height, 1 };
  ib.ci_image.mipLevels = 1;
  ib.ci_image.arrayLayers = 1;
  ib.ci_image.samples = VK_SAMPLE_COUNT_1_BIT;
  ib.ci_image.tiling = VK_IMAGE_TILING_OPTIMAL;
  ib.ci_image.usage =
    VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
    VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT; // レンダリングが終わると捨ててよい
  std::shared_ptr<vke_image_allocated> depth_image
    = std::make_shared<vke_image_allocated>(allocator, std::move(ib));
  vke_image_view::builder vb = { };
  vb.ci.format = depth_fmt;
  vb.ci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
  return std::make_shared<vke_image_view>(depth_image, std::move(vb));
}

VkResult vke_acquire_next_image(
  vke_swapchain_ptr const& swapchain, uint64_t timeout,
  vke_semaphore_ptr const& sem, vke_fence_ptr const& fence,
  uint32_t& swapchain_image_index)
{
  VkResult res = vkAcquireNextImageKHR(swapchain->get_device()->get(),
    swapchain->get(), timeout, sem->get(), fence ? fence->get() : nullptr,
    &swapchain_image_index);
  // resがVK_ERROR_OUT_OF_DATE_KHRまたはVK_SUBOPTIMAL_KHRの場合は、swapchainを
  // 再作成する必要がある。
  return res;
}

VkResult vke_queue_present(vke_device_ptr const& dev,
  vke_present_info const& presentinfo)
{
  auto const& p = presentinfo;
  std::vector<VkSwapchainKHR> swapchains(p.m_swapchains.size());
  std::vector<uint32_t> image_indices(p.m_swapchains.size());
  for (size_t i = 0; i < p.m_swapchains.size(); ++i) {
    swapchains[i] = p.m_swapchains[i].m_swapchain->get();
    image_indices[i] = p.m_swapchains[i].m_index;
  }
  std::vector<VkSemaphore> wait_sems(p.m_wait_semaphores.size());
  for (size_t i = 0; i < p.m_wait_semaphores.size(); ++i) {
    wait_sems[i] = p.m_wait_semaphores[i]->get();
  }
  VkPresentInfoKHR pi = {
    .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
    .waitSemaphoreCount = static_cast<uint32_t>(wait_sems.size()),
    .pWaitSemaphores = wait_sems.data(),
    .swapchainCount = static_cast<uint32_t>(swapchains.size()),
    .pSwapchains = swapchains.data(),
    .pImageIndices = image_indices.data(),
  };
  return vkQueuePresentKHR(dev->get_graphics_queue().m_queue, &pi);
}
