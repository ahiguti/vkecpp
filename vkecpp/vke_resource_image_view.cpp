#include "vke_resource_image_view.hpp"

vke_resource_image_view::vke_resource_image_view(std::string const& name,
  builder const& b, vke_resource_ptr const& image)
  : m_name(name), m_b(b), m_image(image)
{
}

std::string
vke_resource_image_view::get_name() const
{
  return vke_concat("vke_resource_image_view@", std::hex,
    reinterpret_cast<uintptr_t>(this), m_name) + " -> " + m_image->get_name();
}

bool
vke_resource_image_view::is_frequently_updated() const
{
  return m_image->is_frequently_updated();
}

bool
vke_resource_image_view::is_transient() const
{
  return m_image->is_transient();
}

void
vke_resource_image_view::set_usage_transfer_dst()
{
  m_image->set_usage_transfer_dst();
}

void
vke_resource_image_view::set_allocator(vke_allocator_ptr const& allocator,
  size_t frames_num, VkExtent2D const& sc_extent)
{
  m_image->set_allocator(allocator, frames_num, sc_extent);
  if (
    dep_allocator == allocator &&
    m_saved_sc_extent.width == sc_extent.width &&
    m_saved_sc_extent.height == sc_extent.height) {
    // すでに同じアロケータとswapchainサイズでセットされているので何もしない。
    return;
  }
  // アロケータが変わったか、swapchainがリサイズされた。
  dep_allocator = allocator;
  m_saved_sc_extent = sc_extent;
  m_image_view.clear(); /* 画面リサイズなどでdescriptor_setが再作成される
    可能性があるので、image_viewを持っていてたらすべて破棄する。*/
  m_image_view.resize(frames_num);
  for (size_t i = 0; i < frames_num; ++i) {
    update_image_view_if_modified(i);
  }
  m_sampler = nullptr;
}

void
vke_resource_image_view::write_descriptor_if_modified(
  vke_update_descriptor_set& update_descset,
  vke_descriptor_set_ptr const& descset, uint32_t binding,
  VkDescriptorType desctype, VkAccessFlags access, size_t frame_idx)
{
  if (!update_image_view_if_modified(frame_idx)) {
    #if 0
    // image_viewが更新されていないので、何もしない。
    return;
    #endif
  }
  if (desctype == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER) {
    if (m_sampler == nullptr) {
      // samplerが作られていないので作成する。
      m_sampler = std::make_shared<vke_sampler>(
        dep_allocator->get_dep_device(), m_b.b_sampler);
    }
    update_descset.set_image_sampler_if_modified(binding, desctype, access,
      m_image_view[frame_idx], m_sampler);
  } else if (desctype == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
             desctype == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
    update_descset.set_image_sampler_if_modified(binding, desctype, access,
      m_image_view[frame_idx], nullptr);
  } else {
    VKE_ASSERT(false);
  }
}

void
vke_resource_image_view::transfer_if_modified(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  m_image->transfer_if_modified(frame_idx, command_savelist);
}

size_t
vke_resource_image_view::get_num_in_flight_copies() const
{
  return m_image->get_num_in_flight_copies();
}

vke_buffer_ptr
vke_resource_image_view::get_gpu_buffer(size_t frame_idx) const
{
  return m_image->get_gpu_buffer(frame_idx);
}

vke_image_ptr
vke_resource_image_view::get_gpu_image(size_t frame_idx) const
{
  return m_image->get_gpu_image(frame_idx);
}

vke_image_view_ptr
vke_resource_image_view::get_gpu_image_view(size_t frame_idx) const
{
  // この関数が呼ばれるのは、image viewをレンダリングのアタッチメント
  // として使う場合だけ。その場合imageはis_frequently_updatedでなければ
  // ならない。TODO: そのような制限は不要では。
  VKE_ASSERT(m_image->is_frequently_updated());
  VKE_ASSERT(frame_idx < m_image_view.size());
  return m_image_view[frame_idx];
}

std::vector<VkFormat> const&
vke_resource_image_view::get_field_format() const
{
  return m_image->get_field_format();
}

std::vector<uint32_t> const&
vke_resource_image_view::get_field_offset() const
{
  return m_image->get_field_offset();
}

std::vector<uint32_t> const&
vke_resource_image_view::get_field_size() const
{
  return m_image->get_field_size();
}

uint32_t
vke_resource_image_view::get_record_size() const
{
  return m_image->get_record_size();
}

size_t
vke_resource_image_view::get_record_count(size_t frame_idx) const
{
  return m_image->get_record_count(frame_idx);
}

size_t
vke_resource_image_view::get_latest_record_count() const
{
  return m_image->get_latest_record_count();
}

void
vke_resource_image_view::set_record_count(size_t frame_idx,
  size_t record_count, bool truncate_if_possible)
{
  m_image->set_record_count(frame_idx, record_count, truncate_if_possible);
}

bool
vke_resource_image_view::set_image_extent(VkExtent3D const& extent)
{
  if (m_image->set_image_extent(extent)) {
    VKE_LOG_INFO("resource_image_view resize", extent.width, extent.height,
      extent.depth);
    for (size_t fi = 0; fi < m_image_view.size(); ++fi) {
      m_image_view[fi] = nullptr;
      update_image_view_if_modified(fi);
    }
    return true;
  }
  return false;
}

size_t
vke_resource_image_view::get_buffer_size(size_t frame_idx) const
{
  return m_image->get_buffer_size(frame_idx);
}

void *
vke_resource_image_view::map_memory(size_t frame_idx, size_t record_offset,
  size_t record_count,  bool truncate_flag)
{
  return m_image->map_memory(frame_idx, record_offset, record_count,
    truncate_flag);
}

void
vke_resource_image_view::unmap_memory(size_t frame_idx)
{
  m_image->unmap_memory(frame_idx);
}

vke_image_view_ptr
vke_resource_image_view::update_and_get_image_view(size_t frame_idx)
{
  VKE_ASSERT(frame_idx < m_image_view.size());
  update_image_view_if_modified(frame_idx);
  return m_image_view[frame_idx];
}

bool
vke_resource_image_view::update_image_view_if_modified(size_t frame_idx)
{
  VKE_ASSERT(frame_idx < m_image_view.size());
  // m_imageのimageハンドルが更新されていれば、m_image_viewをそれに合わせて
  // 更新し、ディスクリプタセットに書き込む。
  if (m_image_view[frame_idx] != nullptr &&
    m_image->get_gpu_image(frame_idx) ==
    m_image_view[frame_idx]->dep_image) {
    // 現在のimage_viewが参照しているimageがm_imageのimageと同じなら
    // 何もしない。
    return false;
  }
  size_t const prev_idx = (frame_idx == 0)
    ? m_image_view.size() - 1 : frame_idx - 1;
  if (!m_image->is_frequently_updated() &&
    m_image_view[prev_idx] != nullptr &&
    m_image->get_gpu_image(frame_idx) ==
    m_image_view[prev_idx]->dep_image) {
    // 頻繁に更新しないタイプのimageで、前のフレームのimage_viewが参照
    // しているimageがm_imageのimageと同じなら、前のフレームのimage_viewを
    // そのまま使う。
    m_image_view[frame_idx] = m_image_view[prev_idx];
  } else {
    // 新しいimage_viewを作成する。
    m_image_view[frame_idx] = std::make_shared<vke_image_view>(
      m_image->get_gpu_image(frame_idx), m_b.b_image_view);
  }
  return true;
}
