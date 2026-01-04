#ifndef VKE_MEMORY_HPP
#define VKE_MEMORY_HPP

#include <vkecpp/vke_allocator.hpp>

/** vke_memoryは、bufferとimageに共通の、device側またはhost側に割り当てる
 * メモリ領域を保持する構造体。*/
struct vke_memory_allocated : private noncopyable {
  vke_memory_allocated(vke_allocator_ptr const& dep_allocator)
    : dep_allocator(dep_allocator) {
  }
  struct scoped_map_memory : private noncopyable {
    scoped_map_memory(vke_memory_allocated& vkemem0)
      : m_vkemem(vkemem0) {
      m_data = m_vkemem.map_memory();
    }
    ~scoped_map_memory() {
      m_vkemem.unmap_memory();
    }
    void *get() const { return m_data; }
  private:
    vke_memory_allocated& m_vkemem;
    void *m_data = { };
  };
  void *map_memory();
  void unmap_memory() {
    vmaUnmapMemory(dep_allocator->get(), m_allocation);
  }
  size_t size() const {
    return m_num_bytes;
  }
  void invalidate(VkDeviceSize offset = 0,
    VkDeviceSize size = VK_WHOLE_SIZE);
  void flush(VkDeviceSize offset = 0, VkDeviceSize size = VK_WHOLE_SIZE);
  vke_allocator_ptr const dep_allocator = { };
protected:
  VmaAllocation m_allocation = { };
  VkDeviceSize m_num_bytes = { };
};

struct vke_memory_i : private noncopyable {
  virtual ~vke_memory_i() { }
  virtual vke_device_ptr get_dep_device() const noexcept = 0;
};
typedef std::shared_ptr<vke_memory_i> vke_memory_ptr;

#endif

