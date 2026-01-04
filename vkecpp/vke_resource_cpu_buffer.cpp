#include "vke_resource_cpu_buffer.hpp"

vke_resource_cpu_buffer::vke_resource_cpu_buffer(std::string const& name,
  vke_resource_ptr const& gpu_resource, std::string const& initial_data)
  : m_name(name), m_gpu_resource(gpu_resource), m_initial_data(initial_data)
{
  // GPU側リソースに、CPUからの転送先として使用することを知らせる。
  m_gpu_resource->set_usage_transfer_dst();
}

std::string
vke_resource_cpu_buffer::get_name() const
{
  return vke_concat("vke_resource_cpu_buffer@", std::hex,
    reinterpret_cast<uintptr_t>(this), m_name) + " -> " +
    m_gpu_resource->get_name();
}

bool
vke_resource_cpu_buffer::is_frequently_updated() const
{
  return m_gpu_resource->is_frequently_updated();
}

bool
vke_resource_cpu_buffer::is_transient() const
{
  return m_gpu_resource->is_transient();
}

std::vector<VkFormat> const&
vke_resource_cpu_buffer::get_field_format() const
{
  return m_gpu_resource->get_field_format();
}

std::vector<uint32_t> const&
vke_resource_cpu_buffer::get_field_size() const
{
  return m_gpu_resource->get_field_size();
}

std::vector<uint32_t> const&
vke_resource_cpu_buffer::get_field_offset() const
{
  return m_gpu_resource->get_field_offset();
}

uint32_t
vke_resource_cpu_buffer::get_record_size() const
{
  return m_gpu_resource->get_record_size();
}

size_t
vke_resource_cpu_buffer::get_record_count(size_t frame_idx) const
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_stg_buffer.size());
  return m_stg_buffer[idx].m_record_count;
}

size_t
vke_resource_cpu_buffer::get_idx(size_t frame_idx) const
{
  // 頻繁に更新しないタイプのときは、バッファは1つだけもっているので常に
  // 0を返す。そうでないときは、frame数だけバッファを
  // 持っている。
  return is_frequently_updated() ? frame_idx : 0;
}

size_t
vke_resource_cpu_buffer::get_latest_record_count() const
{
  return m_gpu_resource->get_latest_record_count();
}

void
vke_resource_cpu_buffer::set_record_count(size_t frame_idx,
  size_t record_count, bool truncate_if_possible)
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_stg_buffer.size());
  if (m_stg_buffer[idx].m_record_count < record_count ||
      (truncate_if_possible &&
       m_stg_buffer[idx].m_record_count > record_count)) {
    allocate_stg_one(frame_idx, record_count);
  } else {
    m_gpu_resource->set_record_count(frame_idx, record_count,
      truncate_if_possible);
  }
  m_stg_buffer[idx].m_record_count = record_count;
}

bool
vke_resource_cpu_buffer::set_image_extent(VkExtent3D const& extent)
{
  return m_gpu_resource->set_image_extent(extent);
}

size_t
vke_resource_cpu_buffer::get_buffer_size(size_t frame_idx) const
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_stg_buffer.size());
  return m_stg_buffer[idx].m_record_count * m_gpu_resource->get_record_size();
}

vke_buffer_ptr
vke_resource_cpu_buffer::get_stg_buffer(size_t frame_idx) const
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_stg_buffer.size());
  return m_stg_buffer[idx].m_buffer;
}

vke_buffer_ptr
vke_resource_cpu_buffer::get_gpu_buffer(size_t frame_idx) const
{
  return m_gpu_resource->get_gpu_buffer(frame_idx);
}

vke_image_ptr
vke_resource_cpu_buffer::get_gpu_image(size_t frame_idx) const
{
  return m_gpu_resource->get_gpu_image(frame_idx);
}

vke_image_view_ptr
vke_resource_cpu_buffer::get_gpu_image_view(size_t frame_idx) const
{
  return m_gpu_resource->get_gpu_image_view(frame_idx);
}

void
vke_resource_cpu_buffer::transfer_if_modified(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  m_gpu_resource->transfer_if_modified(frame_idx, command_savelist);
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_data_modified.size());
  if (m_data_modified[idx].m_record_count != 0) {
    auto buf = m_gpu_resource->get_gpu_buffer(frame_idx);
    if (buf != nullptr) {
      // メモリバリアを入れる。
      command_savelist.add(vke_buffer_memory_barrier(
        buf, VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,
        command_savelist.get_queue_family_index()));
      // bufferをbufferへ転送する。
      size_t const recoffset = m_data_modified[idx].m_record_offset;
      size_t const reccnt = m_data_modified[idx].m_record_count;
      size_t const recsz = get_record_size();
      command_savelist.add(std::make_unique<vke_cmd_copy_buffer>(
        m_stg_buffer[idx].m_buffer, recoffset * recsz, buf, recoffset * recsz,
        reccnt * recsz));
    }
    auto img = m_gpu_resource->get_gpu_image(frame_idx);
    if (img != nullptr) {
      // bufferをimageへ転送する。
      // まずVK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMALへ遷移する。
      VKE_VERIFY(m_data_modified[idx].m_record_offset == 0,
        "vke_resource_cpu_buffer::transfer_if_modified: "
        "record_offset must be 0 for image transfer.", 0);
        // imageへ転送する場合は一部分だけを指定することはできない。
      command_savelist.add(vke_image_layout_transition(
        img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
        command_savelist.get_queue_family_index()));
      // 転送コマンド発行
      {
        auto const& subres = img->get_subresource_range();
        VkBufferImageCopy image_copy = { };
        image_copy.imageSubresource.aspectMask = subres.aspectMask;
        // mipmapはまだサポートしていない
        image_copy.imageSubresource.mipLevel = 0;
        // 複数layerはまだサポートしていない
        image_copy.imageSubresource.baseArrayLayer = 0;
        image_copy.imageSubresource.layerCount = 1;
        image_copy.imageExtent = img->get_extent();
        command_savelist.add(std::make_unique<vke_cmd_copy_buffer_to_image>(
          m_stg_buffer[idx].m_buffer, img, image_copy));
      }
    }
    m_data_modified[idx] = { };
  }
}

size_t
vke_resource_cpu_buffer::get_num_in_flight_copies() const
{
  return m_stg_buffer.size();
}

void
vke_resource_cpu_buffer::set_allocator(vke_allocator_ptr const& allocator,
  size_t frames_num, VkExtent2D const& sc_extent)
{
  m_gpu_resource->set_allocator(allocator, frames_num, sc_extent);
  if (dep_allocator == allocator) {
    return;
  }
  dep_allocator = allocator;
  m_stg_buffer.clear(); // 以前のアロケータで作成されたbufferを破棄する。
  m_data_modified.clear();
  // update_frequentlyのときは最大in-flight frame数、そうでないときは1つ
  size_t const num = is_frequently_updated() ? frames_num : 1;
  m_stg_buffer.resize(num);
  m_data_modified.resize(num, { });
  if (!m_initial_data.empty()) {
    // 初期データがあるとき
    VKE_ASSERT(m_stg_buffer.size() > 0);
    size_t const record_count = m_initial_data.size() / get_record_size();
    for (size_t fi = 0; fi < num; ++fi) {
      allocate_stg_one(fi, record_count);
      scoped_map_memory sm(*this, fi, 0, record_count, true);
      std::memcpy(sm.get(), m_initial_data.data(),
        m_initial_data.size());
    }
  }
}

void
vke_resource_cpu_buffer::write_descriptor_if_modified(
  vke_update_descriptor_set& upd, vke_descriptor_set_ptr const& descset,
   uint32_t binding, VkDescriptorType desctype, VkAccessFlags access,
   size_t frame_idx)
{
  m_gpu_resource->write_descriptor_if_modified(
    upd, descset, binding, desctype, access, frame_idx);
  #if 0
  // TODO: delegateすればよいのでは？
  upd.set_buffer_if_modified(binding, desctype, get_gpu_buffer(frame_idx), 0,
    get_buffer_size(frame_idx));
  #endif
}

void
vke_resource_cpu_buffer::allocate_stg_one(size_t frame_idx,
  size_t record_count)
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_stg_buffer.size());
  size_t const old_record_count = m_stg_buffer[idx].m_record_count;
  if (record_count > old_record_count) {
    m_data_modified[idx] = {
      .m_record_offset = old_record_count,
      .m_record_count = record_count - old_record_count,
    };
  }
  size_t const sz = record_count * get_record_size();
  {
    vke_buffer_allocated::builder b = { };
    b.ci_allocation.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
    b.buffer_ci.size = sz;
    b.buffer_ci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    m_stg_buffer[idx].m_buffer = std::make_shared<vke_buffer_allocated>(
      dep_allocator, b);
    m_stg_buffer[idx].m_record_count = record_count;
  }
  // GPU側のリソースに、レコード数をセットする。imageのときは
  // extentから計算したレコード数と一致する値でなければならない。
  m_gpu_resource->set_record_count(frame_idx, record_count, true);
}

void *
vke_resource_cpu_buffer::map_memory(size_t frame_idx, size_t map_offset,
  size_t map_count, bool truncate_flag)
{
  VKE_ASSERT(dep_allocator != nullptr);
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_stg_buffer.size());
  size_t const map_max_count = map_offset + map_count;
  if (!is_frequently_updated() || m_stg_buffer[idx].m_buffer == nullptr ||
    m_stg_buffer[idx].m_record_count < map_max_count) {
    // 頻繁に更新しないタイプか、未割当てか、バッファのサイズが足りないので
    // 再割り当てする。注意: 頻繁に更新しないタイプのときは常にtruncateされる。
    allocate_stg_one(frame_idx, map_max_count);
  } else if (truncate_flag) {
    m_stg_buffer[idx].m_record_count = map_max_count;
  }
  m_data_modified[idx] = {
    .m_record_offset = map_offset,
    .m_record_count = map_count,
  };
  void *p = m_stg_buffer[idx].m_buffer->map_memory();
  char *cp = static_cast<char *>(p);
  cp += map_offset * get_record_size();
  return cp;
} 

void
vke_resource_cpu_buffer::unmap_memory(size_t frame_idx)
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_stg_buffer.size());
  m_stg_buffer[idx].m_buffer->unmap_memory();
}
