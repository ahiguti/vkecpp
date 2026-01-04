#ifndef VKE_COMMAND_BUFFER_HPP
#define VKE_COMMAND_BUFFER_HPP

#include <vkecpp/vke_semaphore.hpp>

struct vke_command_pool : private noncopyable {
  struct builder {
    VkCommandPoolCreateInfo ci = { };
  };
  vke_command_pool(vke_device_ptr const& dep_device, builder const& b);
  ~vke_command_pool();
  VkCommandPool get() const { return m_command_pool; }
  uint32_t get_queue_family_index() const { return m_b.ci.queueFamilyIndex; }
  vke_device_ptr const dep_device;
private:
  VkCommandPool m_command_pool = { };
  builder m_b = { };
};
typedef std::shared_ptr<vke_command_pool> vke_command_pool_ptr;

struct vke_command_buffer : private noncopyable {
  struct builder {
    VkCommandBufferAllocateInfo ai = { };
  };
  vke_command_buffer(vke_command_pool_ptr const& dep_command_pool, builder&& b);
  ~vke_command_buffer();
  VkCommandBuffer get() const noexcept { return m_command_buffer; }
  VkCommandBuffer const& get_cref() const noexcept { return m_command_buffer; }
  vke_command_pool_ptr const dep_command_pool;
private:
  VkCommandBuffer m_command_buffer = { };
};
typedef std::shared_ptr<vke_command_buffer> vke_command_buffer_ptr;

void vke_reset_command_buffer(vke_command_buffer_ptr const& command_buffer,
  VkCommandBufferResetFlags flags);

void vke_begin_command_buffer(vke_command_buffer_ptr const& command_buffer,
  VkCommandBufferUsageFlags flags);

void vke_end_command_buffer(vke_command_buffer_ptr const& command_buffer);

struct vke_submit_info {
  struct wait_semaphore {
    wait_semaphore(vke_semaphore_ptr const& semaphore,
      VkPipelineStageFlags stage)
      : m_semaphore(semaphore), m_stage(stage) { }
    vke_semaphore_ptr m_semaphore = { };
    VkPipelineStageFlags m_stage = { };
  };
  void clear();
  std::vector<vke_command_buffer_ptr> m_command_buffers = { };
  std::vector<wait_semaphore> m_wait_semaphores = { };
  std::vector<vke_semaphore_ptr> m_signal_semaphores = { };
};

VkResult vke_queue_submit(vke_device_ptr const& dev,
  vke_submit_info const& submitinfo,
  vke_fence_ptr const& fence, bool to_transfer_queue)
;

#endif

