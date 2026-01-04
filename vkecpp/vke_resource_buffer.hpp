#ifndef VKE_RESOURCE_BUFFER_HPP
#define VKE_RESOURCE_BUFFER_HPP

#include <vkecpp/vke_resource.hpp>
#include <algorithm>

#undef VKE_RESOURCE_BUFFER_DEBUG_DESCRIPTOR

// vke_resource_bufferは、uniform, vertex, instanceなどのバッファを
// 保持するようなvke_resource_i型リソース。
struct vke_resource_buffer : public vke_resource_i {
  struct builder {
    std::string m_name = { };
    VkBufferUsageFlags m_usage = 0;
    uint32_t m_record_size = 0;
    std::vector<VkFormat> m_field_format = { };
    uint32_t m_initial_record_count = 0;
    // 毎フレームCPUやシェーダから更新するデータならm_frequently_updatedをtrueにする。
    // CPUから更新するようなuniformとinstanceはtrue、vertexはfalseにする。
    // m_frequently_updatedがtrueのときは、bufferは
    // in-flightフレーム数だけ用意され、そのbufferの値は使用されるたびに
    // CPUから更新される。そうでないときは、CPUからは更新しないimmutable
    // に使われるbufferが1つだけ用意され、CPUから更新されるときは別のbuffer
    // が割り当てられる。
    bool m_frequently_updated = false;
    // フレームをまたいでデータを保持する必要が無いならtrueにする。
    // is_frequently_updated()と同じ意味かもしれない。統合を検討。
    bool m_transient = false;
  };
  vke_resource_buffer(builder const& b);
  virtual std::string get_name() const override;
  virtual bool is_frequently_updated() const override;
  virtual bool is_transient() const override;
  virtual void set_usage_transfer_dst() override;
  virtual std::vector<VkFormat> const& get_field_format() const override;
  virtual std::vector<uint32_t> const& get_field_size() const override;
  virtual std::vector<uint32_t> const& get_field_offset() const override;
  virtual uint32_t get_record_size() const override;
  virtual size_t get_record_count(size_t frame_idx) const override;
  virtual size_t get_latest_record_count() const override;
  virtual void set_record_count(size_t frame_idx, size_t record_count,
    bool truncate_if_possible) override;
  virtual bool set_image_extent(VkExtent3D const& extent) override;
  virtual size_t get_buffer_size(size_t frame_idx) const override;
  virtual vke_buffer_ptr get_gpu_buffer(size_t frame_idx) const override;
  virtual vke_image_ptr get_gpu_image(size_t frame_idx) const override;
  virtual vke_image_view_ptr get_gpu_image_view(size_t frame_idx) const
    override;
  virtual void transfer_if_modified(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
  virtual size_t get_num_in_flight_copies() const override;
  virtual void set_allocator(vke_allocator_ptr const& allocator,
    size_t frames_num, VkExtent2D const& sc_extent) override;
  virtual void write_descriptor_if_modified(vke_update_descriptor_set& upd,
    vke_descriptor_set_ptr const& descset, uint32_t binding,
    VkDescriptorType desctype, VkAccessFlags access, size_t frame_idx)
    override;
  virtual void *map_memory(size_t frame_idx, size_t record_offset,
    size_t record_count, bool truncate_flag) override;
  // mapしたバッファをunmapする。
  virtual void unmap_memory(size_t frame_idx) override;
private:
  builder const m_b;
  VkBufferUsageFlags m_usage = 0; // m_b.m_usageから変更されることがある。
  // バッファのうちidxでしていされたものだけバッファを割り当てる。
  void allocate_buf_one(size_t frame_idx, size_t record_count);
  // frameのインデックスから、バッファのインデックスを返す。
  size_t get_idx(size_t frame_idx) const;
private:
  std::vector<uint32_t> m_field_size;
  std::vector<uint32_t> m_field_offset;
  // 使用するアロケータ。
  vke_allocator_ptr dep_allocator = { };
  struct buffer_and_record_count {
    vke_buffer_allocated_ptr m_buffer;
    size_t m_record_count = 0;
    vke_buffer_allocated_ptr m_pending_copy_src;
    size_t m_pending_copy_bytes = 0;
  };
  std::vector<buffer_and_record_count> m_gpu_buffer;
  size_t m_latest_record_count = 0;
};
typedef std::shared_ptr<vke_resource_buffer> vke_resource_buffer_ptr;

#endif
