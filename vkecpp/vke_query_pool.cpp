#include <vkecpp/vke_query_pool.hpp>

vke_query_pool::vke_query_pool(vke_device_ptr const& device, builder const& b)
  : dep_device(device)
{
  auto ci = b.ci;
  ci.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
  ci.pNext = nullptr;
  VKE_CHECK_VK(vkCreateQueryPool(dep_device->get(), &ci, nullptr,
    &m_query_pool));
}

vke_query_pool::~vke_query_pool()
{
  if (m_query_pool != VK_NULL_HANDLE) {
    vkDestroyQueryPool(dep_device->get(), m_query_pool, nullptr);
    m_query_pool = VK_NULL_HANDLE;
  }
}

void
vke_cmd_reset_query_pool::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdResetQueryPool(command_buffer->get(), m_query_pool->get(),
    m_first_query, m_query_count);
}

void
vke_cmd_write_timestamp::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdWriteTimestamp(command_buffer->get(), m_pipeline_stage,
    m_query_pool->get(), m_query);
}
