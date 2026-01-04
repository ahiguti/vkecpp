#ifndef VKE_RESOURCE_IMAGE_HPP
#define VKE_RESOURCE_IMAGE_HPP

#include <vkecpp/vke_resource.hpp>

// vke_resource_imageは、imageを保持するようなvke_resource_i型リソース。
struct vke_resource_image : public vke_resource_i {
  struct builder {
    std::string m_name = { };
    vke_image_allocated::builder b_image = { };
    // padを含めたフィールドの大きさの合計。b_image.ci_image.format と整合
    // している必要がある。
    uint32_t m_record_size = 0;
    bool m_frequently_updated = false;
    bool m_transient = false;
    // m_convert_sc_extentが指定されているときは、imageの大きさはswapchainの
    // 大きさにm_convert_sc_extentを適用したものになる。swapchainの大きさが
    // 変更されたときに、この関数が呼ばれてimageの大きさが変更される。nullptrの
    // ときはm_image_builder.ci_image.extentの大きさをそのまま使う。
    std::function<VkExtent2D(VkExtent2D)> m_convert_sc_extent = nullptr;
  };
  vke_resource_image(builder const& b);
  virtual std::string get_name() const override;
  virtual bool is_frequently_updated() const override;
  virtual bool is_transient() const override;
  virtual void set_usage_transfer_dst() override;
  virtual void set_allocator(vke_allocator_ptr const& allocator,
    size_t frames_num, VkExtent2D const& sc_extent) override;
  virtual void write_descriptor_if_modified(vke_update_descriptor_set& upd,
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
  virtual std::vector<uint32_t> const& get_field_size() const override;
  virtual std::vector<uint32_t> const& get_field_offset() const override;
  virtual uint32_t get_record_size() const override;
  virtual size_t get_record_count(size_t frame_idx) const override;
  virtual size_t get_latest_record_count() const override;
  virtual void set_record_count(size_t frame_idx, size_t record_count,
    bool truncate_if_possible) override;
  virtual bool set_image_extent(VkExtent3D const& extent) override;
  virtual size_t get_buffer_size(size_t frame_idx) const override;
  virtual void *map_memory(size_t frame_idx, size_t record_offset,
    size_t record_count, bool truncate_flag) override;
  virtual void unmap_memory(size_t frame_idx) override;
private:
  // frameのインデックスから、バッファのインデックスを返す。
  size_t get_idx(size_t frame_idx) const;
private:
  builder m_b = { };
  // フィールドの型。imageのときはこれは必ず大きさ1。
  std::vector<VkFormat> const m_field_format = { };
  // 最後にset_record_count()でセットされたレコード数。
  size_t m_latest_record_count = 0;
  std::vector<uint32_t> m_field_size = { };
  std::vector<uint32_t> m_field_offset = { };
  // 使用するアロケータ。
  vke_allocator_ptr dep_allocator = { };
  struct image_and_extent {
    vke_image_allocated_ptr m_image = { };
    VkExtent3D m_extent = { };
  };
  // GPU側image。
  std::vector<image_and_extent> m_gpu_image;
};
typedef std::shared_ptr<vke_resource_image> vke_resource_image_ptr;

#endif
