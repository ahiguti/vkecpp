#include <vkecpp/vke_semaphore.hpp>

vke_semaphore::vke_semaphore(vke_device_ptr const& device)
  : dep_device(device)
{
  VkSemaphoreCreateInfo sci = { };
  sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  VKE_CHECK_VK(vkCreateSemaphore(dep_device->get(), &sci, nullptr,
    &m_semaphore));
}

vke_semaphore::~vke_semaphore()
{
  vkDestroySemaphore(dep_device->get(), m_semaphore, nullptr);
}

vke_fence::vke_fence(vke_device_ptr const& device, bool signaled)
  : dep_device(device)
{
  VkFenceCreateInfo fci = { };
  fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fci.flags = signaled ? VK_FENCE_CREATE_SIGNALED_BIT : 0;
  VKE_CHECK_VK(vkCreateFence(dep_device->get(), &fci, nullptr,
    &m_fence));
}

vke_fence::~vke_fence()
{
  vkDestroyFence(dep_device->get(), m_fence, nullptr);
}

VkResult vke_wait_for_fence(vke_fence_ptr const& fence, uint64_t timeout)
{
  VkFence fe = fence->get();
  VkResult r = vkWaitForFences(fence->dep_device->get(), 1,
    &fe, true, timeout);
  if (r != VK_SUCCESS && r != VK_TIMEOUT) {
    VKE_CHECK_VK(r);
  }
  return r;
}

void vke_reset_fence(vke_fence_ptr const& fence)
{
  VkFence fe = fence->get();
  VKE_CHECK_VK(vkResetFences(fence->dep_device->get(), 1, &fe));
}
