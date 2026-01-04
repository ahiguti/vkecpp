#ifndef VKE_RESOURCE_IMAGE_VIEW_HPP
#define VKE_RESOURCE_IMAGE_VIEW_HPP

#include <vkecpp/vke_resource_cpu_buffer.hpp>

// vke_resource_image_viewは、image viewとを保持するvke_resource_i
// 型リソース。ディスクリプタにセットされる場合は、samplerも作られる。
struct vke_resource_image_view : vke_resource_i {
  struct builder {
    vke_image_view::builder b_image_view = { };
    vke_sampler::builder b_sampler = { };
    std::function<VkExtent2D(VkExtent2D)> m_convert_sc_extent = nullptr;
  };
  vke_resource_image_view(std::string const& name, builder const& b,
    vke_resource_ptr const& image);
  virtual std::string get_name() const override;
  virtual bool is_frequently_updated() const override;
  virtual bool is_transient() const override;
  virtual void set_usage_transfer_dst() override;
  virtual void set_allocator(vke_allocator_ptr const& allocator,
    size_t frames_num, VkExtent2D const& sc_extent) override;
  virtual void write_descriptor_if_modified(
    vke_update_descriptor_set& update_descset,
    vke_descriptor_set_ptr const& descset, uint32_t binding,
    VkDescriptorType desctype, VkAccessFlags access, size_t frame_idx)
    override;
  virtual void transfer_if_modified(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
  virtual size_t get_num_in_flight_copies() const override;
  virtual vke_buffer_ptr get_gpu_buffer(size_t frame_idx) const override;
  virtual vke_image_ptr get_gpu_image(size_t frame_idx) const override;
  virtual vke_image_view_ptr get_gpu_image_view(size_t frame_idx) const
    override;
  virtual std::vector<VkFormat> const& get_field_format() const override;
  virtual std::vector<uint32_t> const& get_field_offset() const override;
  virtual std::vector<uint32_t> const& get_field_size() const override;
  virtual uint32_t get_record_size() const override;
  virtual size_t get_record_count(size_t frame_idx) const override;
  virtual size_t get_latest_record_count() const override;
  virtual void set_record_count(size_t frame_idx, size_t record_count,
    bool truncate_if_possible = false) override;
  virtual bool set_image_extent(VkExtent3D const& extent) override;
  virtual size_t get_buffer_size(size_t frame_idx) const override;
  virtual void *map_memory(size_t frame_idx, size_t record_offset,
    size_t record_count, bool truncate_flag)
    override;
  virtual void unmap_memory(size_t frame_idx) override;
public:
  vke_image_view_ptr update_and_get_image_view(size_t frame_idx);
private:
  bool update_image_view_if_modified(size_t frame_idx);
private:
  vke_allocator_ptr dep_allocator = { };
  std::string const m_name = { };
  builder m_b = { };
  // 参照されるimage。
  vke_resource_ptr m_image = { };
  // 常にin-flight frame数分作られる。
  std::vector<vke_image_view_ptr> m_image_view = { };
  // samplerは、一つだけ作られる。
  vke_sampler_ptr m_sampler = { };
  VkExtent2D m_saved_sc_extent = { };
};
typedef std::shared_ptr<vke_resource_image_view>
  vke_resource_image_view_ptr;

#endif
