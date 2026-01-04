#include <vkecpp/vke_memory.hpp>

void *vke_memory_allocated::map_memory() {
  void *data = nullptr;
  VKE_CHECK_VK(vmaMapMemory(dep_allocator->get(), m_allocation, &data));
  return data;
}

void vke_memory_allocated::invalidate(VkDeviceSize offset, VkDeviceSize size) {
  // HOST_COHERENTではないとき読む前にこれを呼ぶ
  VKE_CHECK_VK(vmaInvalidateAllocation(dep_allocator->get(), m_allocation,
    offset, size));
}

void vke_memory_allocated::flush(VkDeviceSize offset, VkDeviceSize size) {
  // HOST_COHERENTではないとき書いた後にこれを呼ぶ
  VKE_CHECK_VK(vmaFlushAllocation(dep_allocator->get(), m_allocation,
    offset, size));
}
