#include <vkecpp/vke_allocator.hpp>

vke_allocator::vke_allocator(vke_device_ptr const& device)
  : dep_device(device) {
  VmaAllocatorCreateInfo ainfo = {
    .physicalDevice = device->get_phy(),
    .device = device->get(),
    .instance = device->dep_instance->get(),
  };
  VmaAllocator rawhnd = { };
  vmaCreateAllocator(&ainfo, &rawhnd);
  m_vma_allocator = rawhnd;
}

vke_allocator::~vke_allocator() {
  vmaDestroyAllocator(m_vma_allocator);
}
