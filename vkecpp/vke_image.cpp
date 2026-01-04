#include <vkecpp/vke_image.hpp>

vke_image_allocated::vke_image_allocated(vke_allocator_ptr const& dep_allocator,
  builder const& b0)
  : vke_memory_allocated(dep_allocator), m_b(b0) {
  VKE_ASSERT(m_b.ci_image.imageType != 0);
  VKE_ASSERT(m_b.ci_image.format != 0);
  VKE_ASSERT(m_b.m_subresource_range.aspectMask != 0);
  m_b.ci_image.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  m_b.ci_image.pNext = nullptr;
  m_b.ci_image.extent.width = std::max(m_b.ci_image.extent.width, 1u);
  m_b.ci_image.extent.height = std::max(m_b.ci_image.extent.height, 1u);
  m_b.ci_image.extent.depth = std::max(m_b.ci_image.extent.depth, 1u);
  VKE_CHECK_VK(vmaCreateImage(dep_allocator->get(), &m_b.ci_image,
    &m_b.ci_allocation, &m_image, &m_allocation, nullptr));
  m_num_bytes = 0;
  if (m_allocation) {
    VmaAllocationInfo ai = { };
    vmaGetAllocationInfo(dep_allocator->get(), m_allocation, &ai);
    m_num_bytes = ai.size;
  }
  m_state.m_layout = m_b.ci_image.initialLayout;
  VKE_LOG_DEBUG("vke_image_allocated VkImage=", m_image, " size=",
    m_num_bytes, " extent=(", m_b.ci_image.extent.width, ", ",
    m_b.ci_image.extent.height, ", ", m_b.ci_image.extent.depth, ")");
}

vke_image_allocated::~vke_image_allocated() {
  if (m_image != VK_NULL_HANDLE) {
    VKE_LOG_DEBUG("~vke_image_allocated VkImage=", m_image);
    vmaDestroyImage(dep_allocator->get(), m_image, m_allocation);
  }
}

vke_image_i::state vke_image_allocated::set_cur_state(state const& st) noexcept {
  state old_state = m_state;
  m_state = st;
  return old_state;
}

void vke_image_allocated::reset_cur_state(bool keep_contents) noexcept {
  if (!keep_contents) {
    m_state.m_stage_mask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    m_state.m_access_mask = 0;
    m_state.m_layout = VK_IMAGE_LAYOUT_UNDEFINED;
  }
  /* m_queue_family_indexは変更しない */
}
