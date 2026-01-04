#include <vkecpp/vke_command_buffer.hpp>

vke_command_pool::vke_command_pool(vke_device_ptr const& dep_device,
  builder const& b)
  : dep_device(dep_device), m_b(b) {
  m_b.ci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  m_b.ci.pNext = nullptr;
  m_b.ci.flags |= VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  VKE_CHECK_VK(vkCreateCommandPool(dep_device->get(), &m_b.ci, nullptr,
    &m_command_pool));
}

vke_command_pool::~vke_command_pool() {
  if (m_command_pool != VK_NULL_HANDLE) {
    vkDestroyCommandPool(dep_device->get(), m_command_pool, nullptr);
  }
}

vke_command_buffer::vke_command_buffer(vke_command_pool_ptr const& dep_command_pool,
  builder&& b)
  : dep_command_pool(dep_command_pool) {
  b.ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  b.ai.pNext = nullptr;
  b.ai.commandPool = dep_command_pool->get();
  b.ai.commandBufferCount = 1;
  vke_device_ptr const dev = dep_command_pool->dep_device;
  VKE_CHECK_VK(vkAllocateCommandBuffers(dev->get(), &b.ai,
    &m_command_buffer));
}

vke_command_buffer::~vke_command_buffer() {
  if (m_command_buffer != VK_NULL_HANDLE) {
    vke_device_ptr const dev = dep_command_pool->dep_device;
    vkFreeCommandBuffers(dev->get(), dep_command_pool->get(), 1,
      &m_command_buffer);
  }
}

void vke_submit_info::clear() {
  m_command_buffers.clear();
  m_wait_semaphores.clear();
  m_signal_semaphores.clear();
}

void vke_reset_command_buffer(vke_command_buffer_ptr const& command_buffer,
  VkCommandBufferResetFlags flags)
{
  VKE_CHECK_VK(vkResetCommandBuffer(command_buffer->get(), flags));
}

void vke_begin_command_buffer(vke_command_buffer_ptr const& command_buffer,
  VkCommandBufferUsageFlags flags)
{
  VkCommandBufferBeginInfo bi = { };
  bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  bi.pNext = nullptr;
  bi.flags = flags;
  VKE_CHECK_VK(vkBeginCommandBuffer(command_buffer->get(), &bi));
}

void vke_end_command_buffer(vke_command_buffer_ptr const& command_buffer)
{
  VKE_CHECK_VK(vkEndCommandBuffer(command_buffer->get()));
}

VkResult vke_queue_submit(vke_device_ptr const& dev,
  vke_submit_info const& submitinfo,
  vke_fence_ptr const& fence, bool to_transfer_queue)
{
  auto const& s = submitinfo;
  VkSubmitInfo si = { };
  si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  si.pNext = nullptr;
  si.waitSemaphoreCount = static_cast<uint32_t>(s.m_wait_semaphores.size());
  std::vector<VkSemaphore> wait_sems(s.m_wait_semaphores.size());
  for (size_t i = 0; i < s.m_wait_semaphores.size(); ++i) {
    wait_sems[i] = s.m_wait_semaphores[i].m_semaphore->get();
  }
  std::vector<VkPipelineStageFlags> wait_stages(s.m_wait_semaphores.size());
  for (size_t i = 0; i < s.m_wait_semaphores.size(); ++i) {
    wait_stages[i] = s.m_wait_semaphores[i].m_stage;
  }
  si.pWaitSemaphores = wait_sems.data();
  si.pWaitDstStageMask = wait_stages.data();
  si.commandBufferCount = static_cast<uint32_t>(s.m_command_buffers.size());
  std::vector<VkCommandBuffer> cmds(s.m_command_buffers.size());
  for (size_t i = 0; i < s.m_command_buffers.size(); ++i) {
    cmds[i] = s.m_command_buffers[i]->get();
  }
  si.pCommandBuffers = cmds.data();
  si.signalSemaphoreCount =
    static_cast<uint32_t>(s.m_signal_semaphores.size());
  std::vector<VkSemaphore> signal_sems(s.m_signal_semaphores.size());
  for (size_t i = 0; i < s.m_signal_semaphores.size(); ++i) {
    signal_sems[i] = s.m_signal_semaphores[i]->get();
  }
  si.pSignalSemaphores = signal_sems.data();
  VkQueue const q = to_transfer_queue
    ? dev->get_transfer_queue().m_queue
    : dev->get_graphics_queue().m_queue;
  return vkQueueSubmit(q, 1, &si, fence ? fence->get() : VK_NULL_HANDLE);
}
