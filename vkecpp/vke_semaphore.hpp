#ifndef VKE_SEMAPHORE_HPP
#define VKE_SEMAPHORE_HPP

#include <vkecpp/vke_device.hpp>

struct vke_semaphore : private noncopyable {
  vke_semaphore(vke_device_ptr const& device);
  ~vke_semaphore();
  VkSemaphore get() const { return m_semaphore; }
  VkSemaphore const& get_cref() const { return m_semaphore; }
private:
  vke_device_ptr const dep_device;
  VkSemaphore m_semaphore = { };
};
typedef std::shared_ptr<vke_semaphore> vke_semaphore_ptr;

struct vke_fence : private noncopyable {
  vke_fence(vke_device_ptr const& device, bool signaled);
  ~vke_fence();
  VkFence get() const { return m_fence; }
  vke_device_ptr const dep_device;
private:
  VkFence m_fence = { };
};
typedef std::shared_ptr<vke_fence> vke_fence_ptr;

VkResult vke_wait_for_fence(vke_fence_ptr const& fence,
  uint64_t timeout = UINT64_MAX);

void vke_reset_fence(vke_fence_ptr const& fence);

#endif
