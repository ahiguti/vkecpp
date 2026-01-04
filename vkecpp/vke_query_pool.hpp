#ifndef VKE_QUERY_POOL
#define VKE_QUERY_POOL

#include <vkecpp/vke_command.hpp>

struct vke_query_pool : private noncopyable {
  struct builder {
    VkQueryPoolCreateInfo ci = { };
  };
  vke_query_pool(vke_device_ptr const& device, builder const& b);
  ~vke_query_pool();
  VkQueryPool get() const noexcept { return m_query_pool; }
private:
  vke_device_ptr const dep_device = { };
  VkQueryPool m_query_pool = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_query_pool> vke_query_pool_ptr;

struct vke_cmd_reset_query_pool : public vke_cmd_i {
  vke_cmd_reset_query_pool(vke_query_pool_ptr const& query_pool,
    uint32_t first_query, uint32_t query_count)
    : m_query_pool(query_pool), m_first_query(first_query),
      m_query_count(query_count) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  vke_query_pool_ptr const m_query_pool;
  uint32_t const m_first_query = 0;
  uint32_t const m_query_count = 0;
};
typedef std::unique_ptr<vke_cmd_reset_query_pool>
  vke_cmd_reset_query_pool_ptr;

struct vke_cmd_write_timestamp : public vke_cmd_i {
  vke_cmd_write_timestamp(vke_query_pool_ptr const& query_pool,
    VkPipelineStageFlagBits pipeline_stage, uint32_t query)
    : m_query_pool(query_pool), m_pipeline_stage(pipeline_stage),
      m_query(query) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  vke_query_pool_ptr const m_query_pool = { };
  VkPipelineStageFlagBits const m_pipeline_stage = { };
  uint32_t const m_query = 0;
};
typedef std::unique_ptr<vke_cmd_write_timestamp>
  vke_cmd_write_timestamp_ptr;

#endif
