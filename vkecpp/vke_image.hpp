#ifndef VKE_IMAGE_HPP
#define VKE_IMAGE_HPP

#include <vkecpp/vke_memory.hpp>

/** vke_image_iは、VkImageを保持するインタフェース。VkImageは常に
 * vkDestroyImageで解放できるとは限らないのでインタフェースにしてある。*/
struct vke_image_i : public vke_memory_i {
  struct state;
  virtual ~vke_image_i() { }
  virtual vke_device_ptr get_dep_device() const noexcept = 0;
  virtual VkImage get() const noexcept = 0;
  virtual VkFormat get_format() const noexcept = 0;
  virtual VkExtent3D get_extent() const noexcept = 0;
  virtual VkImageSubresourceRange const& get_subresource_range()
    const noexcept = 0;
  virtual state const& get_cur_state() const noexcept = 0;
  virtual state set_cur_state(state const& st) noexcept = 0;
  virtual void reset_cur_state(bool keep_contents) noexcept = 0;
};
typedef std::shared_ptr<vke_image_i> vke_image_ptr;

struct vke_image_i::state {
  VkImageLayout m_layout = VK_IMAGE_LAYOUT_UNDEFINED;
  VkPipelineStageFlags m_stage_mask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
  VkAccessFlags m_access_mask = 0;
  uint32_t m_queue_family_index = VK_QUEUE_FAMILY_IGNORED;
};

/** vke_image_allocatedはvkDestroyImageで解放できるVkImageを保持する。*/
struct vke_image_allocated : public vke_image_i, public vke_memory_allocated {
  struct builder {
    VmaAllocationCreateInfo ci_allocation = { };
    VkImageCreateInfo ci_image = {
      .mipLevels = 1,
      .arrayLayers = 1,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .tiling = VK_IMAGE_TILING_OPTIMAL,
      .usage = VK_IMAGE_USAGE_SAMPLED_BIT,
      .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VkImageSubresourceRange m_subresource_range = {
      .aspectMask = VK_IMAGE_ASPECT_NONE,
      .baseMipLevel = 0,
      .levelCount = 1,
      .baseArrayLayer = 0,
      .layerCount = 1,
    };
  };
  vke_image_allocated(vke_allocator_ptr const& dep_allocator,
    builder const& b0);
  ~vke_image_allocated();
  virtual VkImage get() const noexcept override { return m_image; }
  virtual VkFormat get_format() const noexcept override {
    return m_b.ci_image.format;
  }
  virtual VkExtent3D get_extent() const noexcept override {
    return m_b.ci_image.extent;
  }
  virtual vke_device_ptr get_dep_device() const noexcept override {
    return dep_allocator->get_dep_device();
  }
  virtual VkImageSubresourceRange const& get_subresource_range()
    const noexcept override {
    return m_b.m_subresource_range;
  }
  virtual state const& get_cur_state() const noexcept override {
    return m_state;
  }
  virtual state set_cur_state(state const& st) noexcept override;
  virtual void reset_cur_state(bool keep_contents) noexcept override;
  builder const& get_builder() const noexcept {
    return m_b;
  }
private:
  builder m_b;
  VkImage m_image = VK_NULL_HANDLE; /* リソースの寿命は参照カウントで管理する
    ので、ハンドル値は一度セットしたら変更してはならない */
  state m_state = { };
};
typedef std::shared_ptr<vke_image_allocated> vke_image_allocated_ptr;

#endif
