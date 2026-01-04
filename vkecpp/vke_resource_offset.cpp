#include <vkecpp/vke_resource_offset.hpp>

vke_resource_offset::vke_resource_offset(std::string const& name,
  vke_resource_ptr const& base_resource, int offset)
  : m_name(name), m_base_resource(base_resource), m_offset(offset)
{
  VKE_ASSERT(base_resource != nullptr);
}

bool
vke_resource_offset::is_frequently_updated() const
{
  return m_base_resource->is_frequently_updated();
}

void
vke_resource_offset::set_allocator(vke_allocator_ptr const& allocator,
  size_t frames_num, VkExtent2D const& sc_extent)
{
  m_base_resource->set_allocator(allocator, frames_num, sc_extent);
  set_offset_for_frames(frames_num);
}

void
vke_resource_offset::set_record_count(size_t frame_idx, size_t record_count,
  bool truncate_if_possible)
{
  m_base_resource->set_record_count(add_offset(frame_idx), record_count,
    truncate_if_possible);
}

void
vke_resource_offset::transfer_if_modified(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  m_base_resource->transfer_if_modified(add_offset(frame_idx),
    command_savelist);
}

size_t
vke_resource_offset::get_num_in_flight_copies() const
{
  return m_base_resource->get_num_in_flight_copies();
}

void*
vke_resource_offset::map_memory(size_t frame_idx, size_t record_offset,
  size_t record_count, bool truncate_flag)
{
  return m_base_resource->map_memory(add_offset(frame_idx), record_offset,
    record_count, truncate_flag);
}

void
vke_resource_offset::set_offset_for_frames(size_t frames_num)
{
  m_num_frames = frames_num;
  int o_nn = m_offset % static_cast<int>(frames_num);
  while (o_nn < 0) {
    o_nn += static_cast<int>(frames_num);
  }
  m_offset_mod_num_frames = static_cast<size_t>(o_nn);
  VKE_ASSERT(m_offset_mod_num_frames < frames_num);
}

size_t
vke_resource_offset::add_offset(size_t frame_idx) const
{
  VKE_ASSERT(m_num_frames > 0);
  VKE_ASSERT(frame_idx < m_num_frames);
  size_t r = frame_idx + m_offset_mod_num_frames;
  if (r >= m_num_frames) {
    r -= m_num_frames;
  }
  VKE_ASSERT(r < m_num_frames);
  return r;
}
