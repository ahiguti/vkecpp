#include <vkecpp/vke_command.hpp>

void vke_command_savelist::add(vke_cmd_ptr&& cmd) {
  // cmdにnullptrを渡してもよい。
  if (cmd != nullptr) {
    m_cmds.push_back(std::move(cmd));
  }
}

vke_cmd_copy_buffer::vke_cmd_copy_buffer(vke_buffer_ptr const& src,
  size_t src_offset,
  vke_buffer_ptr const& dst, size_t dst_offset, size_t size)
  : m_src(src), m_dst(dst) {
  m_copy.srcOffset = src_offset;
  m_copy.dstOffset = dst_offset;
  m_copy.size = size;
}

void
vke_cmd_copy_buffer::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  VKE_ASSERT(m_copy.srcOffset + m_copy.size <= m_src->size());
  VKE_ASSERT(m_copy.dstOffset + m_copy.size <= m_dst->size());
  // 複数のbufferをコピーすることはサポートしていない
  vkCmdCopyBuffer(command_buffer->get(), m_src->get(), m_dst->get(), 1,
    &m_copy);
}

void
vke_cmd_copy_buffer_to_image::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  // 複数のbufferをコピーすることはサポートしていない
  vkCmdCopyBufferToImage(command_buffer->get(), m_src->get(), m_dst->get(),
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &m_image_copy);
}

void
vke_cmd_bind_pipeline::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdBindPipeline(command_buffer->get(), m_bindpoint, m_pipeline->get());
}

vke_cmd_bind_vertex_buffers::vke_cmd_bind_vertex_buffers(uint32_t firstbinding,
  vke_buffer_ptr const& buffer, size_t offset)
  : m_firstbinding(firstbinding), m_buffer(buffer), m_offset(offset) {
  VKE_ASSERT(offset <= buffer->size());
  VKE_ASSERT(buffer->get_usage() & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
}

void
vke_cmd_bind_vertex_buffers::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  VkBuffer buf = m_buffer->get();
  // 複数のvertex bufferをバインドすることはサポートしていない
  vkCmdBindVertexBuffers(command_buffer->get(), m_firstbinding, 1, &buf,
    &m_offset);
}

vke_cmd_bind_index_buffer::vke_cmd_bind_index_buffer(vke_buffer_ptr const& buffer,
  size_t offset, VkIndexType index_type)
  : m_buffer(buffer), m_offset(offset), m_index_type(index_type) {
  VKE_ASSERT(offset <= buffer->size());
  VKE_ASSERT(buffer->get_usage() & VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
}

void
vke_cmd_bind_index_buffer::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdBindIndexBuffer(command_buffer->get(), m_buffer->get(),
    m_offset, m_index_type);
}

vke_cmd_pipeline_barrier::vke_cmd_pipeline_barrier(
  VkPipelineStageFlags src_stage_mask,
  VkPipelineStageFlags dst_stage_mask,
  std::initializer_list<VkMemoryBarrier> const& memory_barriers,
  std::initializer_list<VkBufferMemoryBarrier> const& buffer_barriers,
  std::initializer_list<vke_buffer_ptr> const& buffers,
  std::initializer_list<VkImageMemoryBarrier> const& image_barriers,
  std::initializer_list<vke_image_ptr> const& images)
  : m_src_stage_mask(src_stage_mask),
    m_dst_stage_mask(dst_stage_mask),
    m_memory_barriers(memory_barriers),
    m_buffer_barriers(buffer_barriers),
    m_buffers(buffers),
    m_image_barriers(image_barriers),
    m_images(images) {
  VKE_ASSERT(src_stage_mask != 0);
  VKE_ASSERT(m_buffer_barriers.size() == buffers.size());
  VKE_ASSERT(m_image_barriers.size() == images.size());
  for (auto& b: m_memory_barriers) {
    b.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    b.pNext = nullptr;
  }
  for (size_t bi = 0; bi < m_buffer_barriers.size(); ++bi) {
    auto& b = m_buffer_barriers[bi];
    b.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    b.pNext = nullptr;
    b.buffer = m_buffers[bi]->get();
  }
  for (size_t bi = 0; bi < m_image_barriers.size(); ++bi) {
    auto& b = m_image_barriers[bi];
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b.pNext = nullptr;
    b.image = m_images[bi]->get();
  }
}

void
vke_cmd_pipeline_barrier::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdPipelineBarrier(command_buffer->get(), m_src_stage_mask,
    m_dst_stage_mask, 0, static_cast<uint32_t>(
      m_memory_barriers.size()), m_memory_barriers.data(),
    static_cast<uint32_t>(m_buffer_barriers.size()),
    m_buffer_barriers.data(),
    static_cast<uint32_t>(m_image_barriers.size()),
    m_image_barriers.data());
}

void
vke_cmd_push_constants::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdPushConstants(command_buffer->get(), m_layout->get(),
    m_stage_flags, m_offset, static_cast<uint32_t>(m_data.size()),
    m_data.data());
}

void
vke_cmd_bind_descriptor_sets::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  VkDescriptorSet ds = m_descriptor_set->get();
  uint32_t const dynamic_count = m_is_dynamic ? 1 : 0;
  // 複数のdescriptor setのバインドはサポートしていない
  // dynamic offsetは一つだけサポートしている
  vkCmdBindDescriptorSets(command_buffer->get(),
    m_bindpoint, m_layout->get(), m_firstset, 1,
    &ds, dynamic_count, m_is_dynamic ? &m_dynamic_offset : nullptr);
}

void
vke_cmd_dispatch::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdDispatch(command_buffer->get(), m_group_count_x,
    m_group_count_y, m_group_count_z);
}

void
vke_cmd_draw::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdDraw(command_buffer->get(), m_vertex_count, m_instance_count,
    m_first_vertex, m_first_instance);
}

void
vke_cmd_draw_indexed::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdDrawIndexed(command_buffer->get(), m_index_count,
    m_instance_count, m_first_index, m_vertex_offset,
    m_first_instance);
}

vke_cmd_ptr
vke_buffer_memory_barrier(vke_buffer_ptr const& buffer,
  VkPipelineStageFlags next_stage_mask, VkAccessFlags next_access_mask,
  uint32_t next_queue_family_index)
{
  vke_buffer_i::state const next_state = {
    .m_stage_mask = next_stage_mask,
    .m_access_mask = next_access_mask,
    .m_queue_family_index = next_queue_family_index,
  };
  vke_buffer_i::state const cur_state = buffer->set_cur_state(next_state);
  /*
  // 同一であってもメモリバリアが必要なことはあるので、省略してはならない。
  if (cur_state.m_stage_mask == next_stage_mask &&
    cur_state.m_access_mask == next_access_mask &&
    cur_state.m_queue_family_index == next_queue_family_index) {
    return nullptr;
  }
  */
  uint32_t src_qfi = VK_QUEUE_FAMILY_IGNORED;
  uint32_t dst_qfi = VK_QUEUE_FAMILY_IGNORED;
  if (cur_state.m_queue_family_index != VK_QUEUE_FAMILY_IGNORED &&
    cur_state.m_queue_family_index != next_queue_family_index) {
    src_qfi = cur_state.m_queue_family_index;
    dst_qfi = next_queue_family_index;
  }
  VkBufferMemoryBarrier ba = {
    .srcAccessMask = cur_state.m_access_mask,
    .dstAccessMask = next_access_mask,
    .srcQueueFamilyIndex = src_qfi,
    .dstQueueFamilyIndex = dst_qfi,
    .offset = 0,
    .size = VK_WHOLE_SIZE,
  };
  return std::make_unique<vke_cmd_pipeline_barrier>(
    cur_state.m_stage_mask, next_stage_mask,
    std::initializer_list<VkMemoryBarrier>(),
    std::initializer_list<VkBufferMemoryBarrier>({ ba }),
    std::initializer_list<vke_buffer_ptr>({ buffer }),
    std::initializer_list<VkImageMemoryBarrier>(),
    std::initializer_list<vke_image_ptr>());
}

vke_cmd_ptr
vke_image_layout_transition(vke_image_ptr const& image,
  VkImageLayout next_layout, VkPipelineStageFlags next_stage_mask,
  VkAccessFlags next_access_mask, uint32_t next_queue_family_index)
{
  vke_image_i::state next_state = {
    .m_layout = next_layout,
    .m_stage_mask = next_stage_mask,
    .m_access_mask = next_access_mask,
    .m_queue_family_index = next_queue_family_index,
  };
  vke_image_i::state const cur_state = image->set_cur_state(next_state);
  /*
  // 同一であってもメモリバリアが必要なことはあるので、省略してはならない。
  if (cur_state.m_layout == next_layout &&
    cur_state.m_stage_mask == next_stage_mask &&
    cur_state.m_access_mask == next_access_mask &&
    cur_state.m_queue_family_index == next_queue_family_index) {
    return nullptr;
  }
  */
  VkPipelineStageFlags src_stage = cur_state.m_stage_mask;
  VkPipelineStageFlags dst_stage = next_stage_mask;
  uint32_t src_qfi = VK_QUEUE_FAMILY_IGNORED;
  uint32_t dst_qfi = VK_QUEUE_FAMILY_IGNORED;
  if (cur_state.m_queue_family_index != VK_QUEUE_FAMILY_IGNORED &&
    cur_state.m_queue_family_index != next_queue_family_index) {
    src_qfi = cur_state.m_queue_family_index;
    dst_qfi = next_queue_family_index;
  }
  VkImageSubresourceRange const& subresource_range =
    image->get_subresource_range();
  VkImageMemoryBarrier ba = {
    .srcAccessMask = cur_state.m_access_mask,
    .dstAccessMask = next_access_mask,
    .oldLayout = cur_state.m_layout,
    .newLayout = next_layout,
    .srcQueueFamilyIndex = src_qfi,
    .dstQueueFamilyIndex = dst_qfi,
    .subresourceRange = {
      .aspectMask = subresource_range.aspectMask,
      .baseMipLevel = 0,
      .levelCount = VK_REMAINING_MIP_LEVELS,
      .baseArrayLayer = 0,
      .layerCount = VK_REMAINING_ARRAY_LAYERS,
    },
  };
  return std::make_unique<vke_cmd_pipeline_barrier>(
    src_stage, dst_stage,
    std::initializer_list<VkMemoryBarrier>(),
    std::initializer_list<VkBufferMemoryBarrier>(),
    std::initializer_list<vke_buffer_ptr>(),
    std::initializer_list<VkImageMemoryBarrier>({ ba }),
    std::initializer_list<vke_image_ptr>({ image }));
}
