#include "vke_resource_buffer.hpp"

vke_resource_buffer::vke_resource_buffer(builder const& b)
  : m_b(b), m_usage(m_b.m_usage)
{
  VKE_ASSERT(m_b.m_record_size != 0);
  if ((m_usage & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) != 0) {
    // vertexまたはinstanceとして使うときは、field_formatは空であっては
    // ならない。それ以外のときは省略してよい。
    VKE_ASSERT(m_b.m_field_format.size() != 0);
  }
  if (m_b.m_field_format.size() != 0) {
    // field_formatが指定されているときは、そのサイズがrecord_size
    // と一致しなければならない。
    m_field_size.resize(m_b.m_field_format.size());
    m_field_offset.resize(m_b.m_field_format.size());
    uint32_t offset = 0;
    for (size_t i = 0; i < m_b.m_field_format.size(); ++i) {
      m_field_size[i] = vke_format_size(m_b.m_field_format[i]);
      m_field_offset[i] = offset;
      offset += m_field_size[i];
    }
    VKE_ASSERT(offset == m_b.m_record_size);
  }
}

std::string
vke_resource_buffer::get_name() const
{
  return vke_concat("vke_resource_buffer@", std::hex,
    reinterpret_cast<uintptr_t>(this), m_b.m_name);
}

bool
vke_resource_buffer::is_frequently_updated() const
{
  return m_b.m_frequently_updated;
}

bool
vke_resource_buffer::is_transient() const
{
  return m_b.m_transient;
}

void
vke_resource_buffer::set_usage_transfer_dst()
{
  // CPUからのデータ転送先になることを知らせる。バッファの中身を
  // 保持したままリサイズできるように、転送元としても使えるようにする。
  m_usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT
    | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
}

std::vector<VkFormat> const&
vke_resource_buffer::get_field_format() const
{
  return m_b.m_field_format;
}

std::vector<uint32_t> const&
vke_resource_buffer::get_field_size() const
{
  return m_field_size;
}

std::vector<uint32_t> const&
vke_resource_buffer::get_field_offset() const
{
  return m_field_offset;
}

uint32_t
vke_resource_buffer::get_record_size() const
{
  return m_b.m_record_size;
}

size_t
vke_resource_buffer::get_record_count(size_t frame_idx) const
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_buffer.size());
  return m_gpu_buffer[idx].m_record_count;
}

size_t
vke_resource_buffer::get_latest_record_count() const
{
  #ifdef DEBUG
  for (size_t fi = 0; fi < m_gpu_buffer.size(); ++fi) {
    VKE_ASSERT(m_gpu_buffer[fi].m_record_count == m_latest_record_count);
  }
  #endif
  return m_latest_record_count;
}

size_t
vke_resource_buffer::get_idx(size_t frame_idx) const
{
  // 頻繁に更新しないタイプのときは、バッファは1つだけもっているので常に
  // 0を返す。そうでないときは、frame数だけバッファを
  // 持っている。
  return m_b.m_frequently_updated ? frame_idx : 0;
}

void
vke_resource_buffer::set_record_count(size_t frame_idx,
  size_t record_count, bool truncate_if_possible)
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_buffer.size());
  if (m_gpu_buffer[idx].m_buffer == nullptr ||
    m_gpu_buffer[idx].m_record_count < record_count ||
    (truncate_if_possible &&
     m_gpu_buffer[idx].m_record_count > record_count)) {
    allocate_buf_one(idx, record_count);
  }
}

bool
vke_resource_buffer::set_image_extent(VkExtent3D const& extent)
{
  VKE_ASSERT(false);
  return false;
}

size_t
vke_resource_buffer::get_buffer_size(size_t frame_idx) const
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_buffer.size());
  return m_gpu_buffer[idx].m_record_count * m_b.m_record_size;
}

vke_buffer_ptr
vke_resource_buffer::get_gpu_buffer(size_t frame_idx) const
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_buffer.size());
  return m_gpu_buffer[idx].m_buffer;
}

vke_image_ptr
vke_resource_buffer::get_gpu_image(size_t frame_idx) const
{
  return nullptr;
}

vke_image_view_ptr
vke_resource_buffer::get_gpu_image_view(size_t frame_idx) const
{
  return nullptr;
}

void
vke_resource_buffer::transfer_if_modified(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  size_t const idx = get_idx(frame_idx);
  VKE_ASSERT(idx < m_gpu_buffer.size());
  auto& buf = m_gpu_buffer[idx];
  if (!m_b.m_frequently_updated && buf.m_pending_copy_src != nullptr) {
    // リサイズ時に古いバッファから新しいバッファへ内容をコピーする。
    // m_pending_copy_srcはallocate_buf_one()でリサイズ時にセットされる。
    if (buf.m_pending_copy_bytes > 0) {
      command_savelist.add(vke_buffer_memory_barrier(
        buf.m_pending_copy_src,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_READ_BIT,
        command_savelist.get_queue_family_index()));
      command_savelist.add(vke_buffer_memory_barrier(
        buf.m_buffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,
        command_savelist.get_queue_family_index()));
      command_savelist.add(std::make_unique<vke_cmd_copy_buffer>(
        buf.m_pending_copy_src, 0, buf.m_buffer, 0,
        buf.m_pending_copy_bytes));
    }
    buf.m_pending_copy_src.reset();
    buf.m_pending_copy_bytes = 0;
  }
}

size_t
vke_resource_buffer::get_num_in_flight_copies() const
{
  return m_gpu_buffer.size();
}

void
vke_resource_buffer::set_allocator(vke_allocator_ptr const& allocator,
  size_t frames_num, VkExtent2D const& sc_extent)
{
  if (dep_allocator == allocator) {
    return;
  }
  dep_allocator = allocator;
  m_gpu_buffer.clear(); // 以前のアロケータで作成されたbufferを破棄する。
  // update_frequentlyのときは最大in-flight frame数、そうでないときは1つ
  size_t const num = m_b.m_frequently_updated ? frames_num : 1;
  if (m_gpu_buffer.size() == num) {
    return;
  }
  m_gpu_buffer.resize(num);
  for (size_t fi = 0; fi < num; ++fi) {
    if (m_gpu_buffer[fi].m_buffer == nullptr) {
      m_gpu_buffer[fi].m_record_count = m_b.m_initial_record_count;
    }
    // バッファを割り当てる
    set_record_count(fi, m_gpu_buffer[fi].m_record_count, true);
  } 
}

void
vke_resource_buffer::write_descriptor_if_modified(
  vke_update_descriptor_set& upd, vke_descriptor_set_ptr const& descset,
   uint32_t binding, VkDescriptorType desctype, VkAccessFlags access,
   size_t frame_idx)
{
  auto sz = get_buffer_size(frame_idx);
  #ifdef VKE_RESOURCE_BUFFER_DEBUG_DESCRIPTOR
  VKE_LOG_DEBUG("vke_resource_buffer@", m_name,
    "::write_descriptor_if_modified",
    "binding=", binding, "desctype=", desctype, "frame_idx=", frame_idx,
    "size=", sz);
  #endif
  upd.set_buffer_if_modified(binding, desctype, get_gpu_buffer(frame_idx),
    0, sz == 0 ? VK_WHOLE_SIZE : sz);
    // 長さが0のときに0を指定するとエラーになるので、VK_WHOLE_SIZEを指定する。
}

void
vke_resource_buffer::allocate_buf_one(size_t idx, size_t record_count)
{
  VKE_ASSERT(idx < m_gpu_buffer.size());
  m_latest_record_count = record_count;
  size_t const sz = record_count * m_b.m_record_size;
  vke_buffer_allocated_ptr old_buffer = m_gpu_buffer[idx].m_buffer;
  size_t const old_record_count = m_gpu_buffer[idx].m_record_count;
  vke_buffer_allocated_ptr new_buffer = { };
  {
    vke_buffer_allocated::builder b = {
      .ci_allocation = {
        .usage = VMA_MEMORY_USAGE_GPU_ONLY,
      },
      .buffer_ci = {
        .size = sz,
        .usage = m_usage,
      },
    };
    new_buffer = std::make_shared<vke_buffer_allocated>(dep_allocator, b);
    VKE_LOG_DEBUG(get_name(), idx, "buffer allocated", std::hex,
      reinterpret_cast<uintptr_t>(new_buffer.get()),
      std::dec, "size", sz);
  }
  if (!m_b.m_frequently_updated && old_buffer != nullptr) {
    // リサイズ時に古いバッファから新しいバッファへ内容をコピーする。
    // m_pending_copy_srcはtransfer_if_modified()でコピーコマンドが積まれる。
    size_t const copy_records = std::min(old_record_count, record_count);
    size_t const copy_bytes = copy_records * m_b.m_record_size;
    if (copy_bytes > 0) {
      m_gpu_buffer[idx].m_pending_copy_src = std::move(old_buffer);
      m_gpu_buffer[idx].m_pending_copy_bytes = copy_bytes;
    } else {
      m_gpu_buffer[idx].m_pending_copy_src.reset();
      m_gpu_buffer[idx].m_pending_copy_bytes = 0;
    }
  } else {
    m_gpu_buffer[idx].m_pending_copy_src.reset();
    m_gpu_buffer[idx].m_pending_copy_bytes = 0;
  }
  m_gpu_buffer[idx].m_buffer = std::move(new_buffer);
  m_gpu_buffer[idx].m_record_count = record_count;
}

void *
vke_resource_buffer::map_memory(size_t frame_idx, size_t record_offset,
  size_t record_count, bool truncate_flag)
{
  VKE_ASSERT(false);
  return nullptr;
} 

void
vke_resource_buffer::unmap_memory(size_t frame_idx)
{
  VKE_ASSERT(false);
}
