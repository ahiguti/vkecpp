#include "vke_resource_image.hpp"

vke_resource_image::vke_resource_image(builder const& b)
  : m_b(b), m_field_format({ m_b.b_image.ci_image.format })
{
  VKE_ASSERT(m_b.m_record_size != 0);
  VKE_ASSERT(m_b.b_image.ci_image.imageType != 0);
  VKE_ASSERT(m_b.b_image.ci_image.format != 0);
  VKE_ASSERT(m_b.b_image.m_subresource_range.aspectMask != 0);
  VKE_ASSERT(m_field_format.size() == 1);
}

std::string
vke_resource_image::get_name() const
{
  return vke_concat("vke_resource_image@",
    std::hex, reinterpret_cast<uintptr_t>(this), m_b.m_name);
}

bool
vke_resource_image::is_frequently_updated() const
{
  return m_b.m_frequently_updated;
}

bool
vke_resource_image::is_transient() const
{
  return false;
}

void
vke_resource_image::set_usage_transfer_dst()
{
  m_b.b_image.ci_image.usage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
}

void
vke_resource_image::set_allocator(vke_allocator_ptr const& allocator,
  size_t frames_num, VkExtent2D const& sc_extent)
{
  bool resize_flag = false;
  if (m_b.m_convert_sc_extent != nullptr) {
    // m_convert_sc_extentが指定されているときは、このimageの大きさはswapchainの
    // 大きさにm_convert_sc_extentを適用したものにする。
    VkExtent2D const e2d = m_b.m_convert_sc_extent(sc_extent);
    VkExtent3D const e3d = { e2d.width, e2d.height, 1 };
    auto& oe = m_b.b_image.ci_image.extent;
    if (oe.width != e3d.width || oe.height != e3d.height ||
        oe.depth != e3d.depth) {
      oe = e3d;
      resize_flag = true; // このimageの大きさが変更された。
      VKE_LOG_INFO("vke_resource_image extent changed to (",
        oe.width, oe.height, oe.depth, ")");
    }
  }
  if (dep_allocator == allocator && !resize_flag) {
    return;
  }
  dep_allocator = allocator;
  m_gpu_image.clear(); // 以前のアロケータで作成されたimageを破棄する。
  // update_frequentlyのときは最大in-flight frame数、そうでないときは1つ
  size_t const num = m_b.m_frequently_updated ? frames_num : 1;
  m_gpu_image.resize(num);
  for (size_t fi = 0; fi < num; ++fi) {
    if (m_gpu_image[fi].m_image == nullptr) {
      m_gpu_image[fi].m_extent = m_b.b_image.ci_image.extent;
    }
    m_gpu_image[fi].m_image = nullptr;
  }
  // imageを割り当てる
  set_image_extent(m_gpu_image[0].m_extent);
}

void
vke_resource_image::write_descriptor_if_modified(
  vke_update_descriptor_set& upd, vke_descriptor_set_ptr const& descset,
   uint32_t binding, VkDescriptorType desctype, VkAccessFlags access,
   size_t frame_idx)
{
}

void
vke_resource_image::transfer_if_modified(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
}

size_t
vke_resource_image::get_num_in_flight_copies() const
{
  return m_gpu_image.size();
}

vke_buffer_ptr
vke_resource_image::get_gpu_buffer(size_t frame_idx) const
{
  return nullptr;
}

vke_image_ptr
vke_resource_image::get_gpu_image(size_t frame_idx) const
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_image.size());
  return m_gpu_image[idx].m_image;
}

vke_image_view_ptr
vke_resource_image::get_gpu_image_view(size_t frame_idx) const
{
  return nullptr;
}

std::vector<VkFormat> const&
vke_resource_image::get_field_format() const
{
  return m_field_format;
}

std::vector<uint32_t> const&
vke_resource_image::get_field_size() const
{
  return m_field_size;
}

std::vector<uint32_t> const&
vke_resource_image::get_field_offset() const
{
  return m_field_offset;
}

uint32_t
vke_resource_image::get_record_size() const
{
  return m_b.m_record_size;
}

size_t
vke_resource_image::get_record_count(size_t frame_idx) const
{
  auto const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_image.size());
  auto const& extent = m_gpu_image[idx].m_extent;
  uint32_t const v = extent.width * extent.height * extent.depth;
  return v;
}

size_t
vke_resource_image::get_latest_record_count() const
{
  return m_latest_record_count;
}

void
vke_resource_image::set_record_count(size_t frame_idx, size_t record_count,
  bool truncate_if_possible)
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_image.size());
  size_t const cnt = get_record_count(idx);
  VKE_ASSERT(record_count == cnt);
  if (m_gpu_image[idx].m_image != nullptr) {
    return;
  }
  auto b = m_b.b_image;
  b.ci_image.extent = m_gpu_image[idx].m_extent;
  m_gpu_image[idx].m_image =
    std::make_shared<vke_image_allocated>(dep_allocator, b);
  VKE_LOG_DEBUG(get_name(), frame_idx, "image allocated", std::hex, 
    reinterpret_cast<uintptr_t>(m_gpu_image[idx].m_image.get()),
    std::dec, "extent", m_gpu_image[idx].m_extent.width,
    m_gpu_image[idx].m_extent.height, m_gpu_image[idx].m_extent.depth);
}

bool
vke_resource_image::set_image_extent(VkExtent3D const& extent)
{
  m_latest_record_count =
    static_cast<size_t>(extent.width) * extent.height * extent.depth;
  m_b.b_image.ci_image.extent = extent;
  VKE_LOG_DEBUG(get_name(), "set image extent to (",
    extent.width, extent.height, extent.depth, ")");
  bool resized = false;
  for (size_t idx = 0; idx < m_gpu_image.size(); ++idx) {
    auto const& e = m_gpu_image[idx].m_extent;
    if (m_gpu_image[idx].m_image != nullptr &&
      e.width == extent.width &&
      e.height == extent.height &&
      e.depth == extent.depth) {
      continue;
    }
    m_gpu_image[idx].m_extent = extent;
    if (m_gpu_image[idx].m_image != nullptr) {
      m_gpu_image[idx].m_image.reset();
    }
    // 再割り当てする
    set_record_count(idx, get_record_count(idx), true);
    resized = true;
  }
  return resized;
}

size_t
vke_resource_image::get_buffer_size(size_t frame_idx) const
{
  return get_record_size() * get_record_count(frame_idx);
}

void *
vke_resource_image::map_memory(size_t frame_idx, size_t record_offset,
  size_t record_count, bool truncate_flag)
{
  VKE_ASSERT(false);
  return nullptr;
} 

void
vke_resource_image::unmap_memory(size_t frame_idx)
{
  VKE_ASSERT(false);
}

size_t
vke_resource_image::get_idx(size_t frame_idx) const
{
  // 頻繁に更新しないタイプのときは、バッファは1つだけもっているので常に
  // 0を返す。そうでないときは、frame数だけバッファを持っている。
  return m_b.m_frequently_updated ? frame_idx : 0;
}
