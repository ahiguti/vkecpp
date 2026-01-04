#ifndef VKE_DESCRIPTOR_HPP
#define VKE_DESCRIPTOR_HPP

#include <vkecpp/vke_buffer.hpp>
#include <vkecpp/vke_sampler.hpp>
#include <vkecpp/vke_image_view.hpp>

#undef VKE_DESCRIPTOR_DEBUG_UPDATE

/** scoped_vk_descriptor_set_layoutはVkDescriptorSetLayoutのラッパーで、
 * ディスクリプタセットのレイアウト定義を保持する。*/
struct vke_descriptor_set_layout : private noncopyable {
  struct builder {
    void add_binding(uint32_t binding, VkDescriptorType ty,
      VkShaderStageFlags stage);
    std::vector<VkDescriptorSetLayoutBinding> m_bindings = { };
  };
  vke_descriptor_set_layout(vke_device_ptr const& dep_device, builder&& b);
  ~vke_descriptor_set_layout();
  VkDescriptorSetLayout get() const {
    return m_layout;
  }
  vke_device_ptr const dep_device = { };
private:
  VkDescriptorSetLayout m_layout = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_descriptor_set_layout>
  vke_descriptor_set_layout_ptr;

/** scoped_vk_descriptor_poolはVkDescriptorPoolのラッパーで、ディスクリプタ
 * セット割り当て元のプールを保持する */
struct vke_descriptor_pool : private noncopyable {
  struct builder {
    uint32_t m_max_sets = 10;
    std::vector<VkDescriptorPoolSize> m_sizes = { };
  };
  vke_descriptor_pool(vke_device_ptr const& dep_device, builder const& b);
  ~vke_descriptor_pool();
  VkDescriptorPool get() const { return m_pool; }
  vke_device_ptr const dep_device = { };
private:
  VkDescriptorPool m_pool = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_descriptor_pool> vke_descriptor_pool_ptr;

/** scoped_vk_descriptor_setはVkDescriptorSetのラッパーで、ディスクリプタ
 * セットを保持する。*/
struct vke_descriptor_set {
  vke_descriptor_set(std::string const& name,
    vke_descriptor_pool_ptr const& dep_pool,
    vke_descriptor_set_layout_ptr const& dep_layout);
  vke_descriptor_pool_ptr const dep_pool = { };
  vke_descriptor_set_layout_ptr const dep_layout = { };
  ~vke_descriptor_set();
  VkDescriptorSet get() const { return m_desc_set; }
  std::string const m_name;
private:
  VkDescriptorSet m_desc_set = { };
};
typedef std::shared_ptr<vke_descriptor_set> vke_descriptor_set_ptr;

/* vke_update_descriptor_setは vkUpdateDescriptorSetsのwrapperで、
* ディスクリプタセットの更新を行う。vke_descriptor_setごとに一つ作る。*/
struct vke_update_descriptor_set {
  vke_update_descriptor_set(vke_descriptor_set_ptr const& dst_set)
    : m_dst_set(dst_set) { }
  struct write_descriptor_if_modified {
    struct buffer_info {
      vke_buffer_ptr m_buffer = { };
      VkDeviceSize m_offset = 0;
      VkDeviceSize m_range = 0;
      bool operator ==(buffer_info const& other) const;
      bool operator !=(buffer_info const& other) const
        { return !(*this == other); }
    };
    struct image_info {
      vke_sampler_ptr m_sampler = { };
      vke_image_view_ptr m_image_view = { };
      bool operator == (image_info const& other) const;
      bool operator != (image_info const& other) const
        { return !(*this == other); }
    };
    VkDescriptorType m_type = { };
    VkAccessFlags m_access = 0;
    uint32_t m_binding = 0;
    buffer_info m_buffer_info = { }; // bufferのとき使用
    image_info m_image_info = { };   // image(sampler)のとき使用
    bool m_modified = false;
  };
  void set_entry_if_modified(write_descriptor_if_modified&& e);
  void set_buffer_if_modified(uint32_t binding, VkDescriptorType typ,
    vke_buffer_ptr const& buffer, VkDeviceSize offset, VkDeviceSize range);
  void set_image_sampler_if_modified(uint32_t binding, VkDescriptorType typ,
    VkAccessFlags access, vke_image_view_ptr const& image_view,
    vke_sampler_ptr const& sampler);
  struct write_entry {
    VkWriteDescriptorSet m_write_descriptor_set = { };
    VkDescriptorBufferInfo m_buffer_info = { };
    VkDescriptorImageInfo m_image_info = { };
  };
  void operator ()(vke_device_ptr const& device);
  std::vector<write_descriptor_if_modified> m_entries;
private:
  vke_descriptor_set_ptr const m_dst_set = { };
  std::vector<write_entry> m_write_entries = { };
  std::vector<VkWriteDescriptorSet> m_write_entries_arr = { };
};
typedef std::shared_ptr<vke_update_descriptor_set>
  vke_update_descriptor_set_ptr;

#endif
