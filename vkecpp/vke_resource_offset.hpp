#ifndef VKE_RESOURCE_OFFSET_HPP
#define VKE_RESOURCE_OFFSET_HPP

#include <vkecpp/vke_resource.hpp>

// vke_resource_offsetは、base_resourceのframe_idxに対してオフセット値
// を加算したbufferやimageを返すようにするアダプタ。ping-pongバッファのような
// リソースの使い方をするために使う。
struct vke_resource_offset : public vke_resource_i {
  vke_resource_offset(std::string const& name,
    vke_resource_ptr const& base_resource, int offset)
  ;
  virtual std::string get_name() const override { return m_name; }
  virtual bool is_frequently_updated() const override;
  virtual bool is_transient() const override {
    return m_base_resource->is_transient();
  }
  virtual void set_usage_transfer_dst() override {
    m_base_resource->set_usage_transfer_dst();
  }
  virtual std::vector<VkFormat> const& get_field_format() const override {
    return m_base_resource->get_field_format();
  }
  virtual std::vector<uint32_t> const& get_field_size() const override {
    return m_base_resource->get_field_size();
  }
  virtual std::vector<uint32_t> const& get_field_offset() const override {
    return m_base_resource->get_field_offset();
  }
  virtual uint32_t get_record_size() const override {
    return m_base_resource->get_record_size();
  }
  virtual size_t get_record_count(size_t frame_idx) const override {
    return m_base_resource->get_record_count(add_offset(frame_idx));
  }
  virtual size_t get_latest_record_count() const override {
    return m_base_resource->get_latest_record_count();
  }
  virtual void set_record_count(size_t frame_idx, size_t record_count,
    bool truncate_if_possible) override;
  virtual bool set_image_extent(VkExtent3D const& extent) override {
    return m_base_resource->set_image_extent(extent);
  }
  virtual size_t get_buffer_size(size_t frame_idx) const override {
    return m_base_resource->get_buffer_size(add_offset(frame_idx));
  }
  virtual vke_buffer_ptr get_gpu_buffer(size_t frame_idx) const override {
    return m_base_resource->get_gpu_buffer(add_offset(frame_idx));
  }
  virtual vke_image_ptr get_gpu_image(size_t frame_idx) const override {
    return m_base_resource->get_gpu_image(add_offset(frame_idx));
  }
  virtual vke_image_view_ptr get_gpu_image_view(size_t frame_idx) const
    override {
    return m_base_resource->get_gpu_image_view(add_offset(frame_idx));
  }
  virtual void transfer_if_modified(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
  virtual size_t get_num_in_flight_copies() const override;
  virtual void set_allocator(vke_allocator_ptr const& allocator,
    size_t frames_num, VkExtent2D const& sc_extent) override;
  virtual void write_descriptor_if_modified(vke_update_descriptor_set& upd,
    vke_descriptor_set_ptr const& descset, uint32_t binding,
    VkDescriptorType desctype, VkAccessFlags access, size_t frame_idx)
    override {
    m_base_resource->write_descriptor_if_modified(upd, descset, binding,
      desctype, access, add_offset(frame_idx));
  }
  virtual void *map_memory(size_t frame_idx, size_t record_offset,
    size_t record_count, bool truncate_flag) override;
  // mapしたバッファをunmapする。
  virtual void unmap_memory(size_t frame_idx) override {
    m_base_resource->unmap_memory(add_offset(frame_idx));
  }
private:
  void set_offset_for_frames(size_t frames_num);
  size_t add_offset(size_t frame_idx) const;
private:
  std::string const m_name = { };
  vke_resource_ptr const m_base_resource = { };
  int const m_offset = 0;
  size_t m_num_frames = 0;
  size_t m_offset_mod_num_frames = 0;
};
typedef std::shared_ptr<vke_resource_offset> vke_resource_offset_ptr;

#endif
