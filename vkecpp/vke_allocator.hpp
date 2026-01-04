#ifndef VKE_ALLOCATOR_HPP
#define VKE_ALLOCATOR_HPP

#include <vkecpp/vke_device.hpp>

struct vke_allocator : private noncopyable {
  vke_allocator(vke_device_ptr const& device);
  VmaAllocator get() const noexcept { return m_vma_allocator; }
  vke_device_ptr get_dep_device() const noexcept { return dep_device; }
  ~vke_allocator();
private:
  vke_device_ptr const dep_device;
  VmaAllocator m_vma_allocator = { };
};
typedef std::shared_ptr<vke_allocator> vke_allocator_ptr;

#endif

