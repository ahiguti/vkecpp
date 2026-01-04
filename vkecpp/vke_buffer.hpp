#ifndef VKE_BUFFER_HPP
#define VKE_BUFFER_HPP

#include <vkecpp/vke_memory.hpp>

/** vke_buffer_iは、VkBufferを保持するインタフェース。VkBufferは常に
 * vkDestroyBufferで解放できるとは限らないのでインタフェースにしてある。*/
struct vke_buffer_i : public vke_memory_i {
  struct state;
  virtual ~vke_buffer_i() { }
  virtual VkBuffer get() const noexcept = 0;
  virtual size_t size() const noexcept = 0;
  virtual VkBufferUsageFlags get_usage() const noexcept = 0;
  virtual state const& get_cur_state() const noexcept = 0;
  virtual state set_cur_state(state const& st) noexcept = 0;
  virtual void reset_cur_state(bool keep_contents) noexcept = 0;
};
typedef std::shared_ptr<vke_buffer_i> vke_buffer_ptr;

struct vke_buffer_i::state {
  VkPipelineStageFlags m_stage_mask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
  VkAccessFlags m_access_mask = 0;
  uint32_t m_queue_family_index = VK_QUEUE_FAMILY_IGNORED;
};

/** vke_buffer_allocatedはvkDestroyBufferで解放できるVkBufferを保持する。*/
struct vke_buffer_allocated
  : public vke_buffer_i, public vke_memory_allocated {
  struct builder {
    VmaAllocationCreateInfo ci_allocation = { };
    VkBufferCreateInfo buffer_ci = { };
  };
  ~vke_buffer_allocated();
  vke_buffer_allocated(vke_allocator_ptr const& dep_allocator,
    builder const& b0);
  virtual vke_device_ptr get_dep_device() const noexcept override {
    return dep_allocator->get_dep_device();
  }
  virtual VkBuffer get() const noexcept override { return m_buffer; }
  virtual size_t size() const noexcept override { return m_num_bytes; }
  virtual VkBufferUsageFlags get_usage() const noexcept override {
    return m_b.buffer_ci.usage;
  }
  virtual state const& get_cur_state() const noexcept override {
    return m_state;
  }
  virtual state set_cur_state(state const& st) noexcept override;
  virtual void reset_cur_state(bool keep_contents) noexcept override;
private:
  vke_buffer_allocated::builder m_b = { };
  VkBuffer m_buffer = VK_NULL_HANDLE;
  state m_state = { };
};
typedef std::shared_ptr<vke_buffer_allocated> vke_buffer_allocated_ptr;

#endif

