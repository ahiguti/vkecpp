#include <vkecpp/vke_buffer.hpp>

vke_buffer_allocated::~vke_buffer_allocated() {
  if (m_buffer != VK_NULL_HANDLE) {
    vmaDestroyBuffer(dep_allocator->get(), m_buffer, m_allocation);
  }
}

vke_buffer_allocated::vke_buffer_allocated(vke_allocator_ptr const& dep_allocator,
  builder const& b0)
  : vke_memory_allocated(dep_allocator), m_b(b0) {
  m_b.buffer_ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  m_b.buffer_ci.pNext = nullptr;
  if (m_b.buffer_ci.size == 0) {
    m_b.buffer_ci.size = 1; // size=0の割当ては禁止されている
  }
  VKE_CHECK_VK(vmaCreateBuffer(dep_allocator->get(), &m_b.buffer_ci,
    &m_b.ci_allocation, &m_buffer, &m_allocation, nullptr));
  m_num_bytes = m_b.buffer_ci.size;
}

vke_buffer_i::state vke_buffer_allocated::set_cur_state(state const& st) noexcept {
  state old_state = m_state;
  m_state = st;
  return old_state;
}

void vke_buffer_allocated::reset_cur_state(bool keep_contents) noexcept {
  if (!keep_contents) {
    m_state.m_stage_mask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    m_state.m_access_mask = 0;
  }
}
