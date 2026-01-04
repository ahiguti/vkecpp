#include "vke_renderer_compute.hpp"

#undef VKE_RENDERER_COMPUTE_DEBUG_DISPATCH

vke_renderer_compute::vke_renderer_compute(std::string const& name,
  builder const& b)
  : vke_renderer_base(name), m_b(b)
{
}

void
vke_renderer_compute::reinit_renderer(vke_surface_ptr const& surface,
  vke_device_ptr& device, vke_allocator_ptr& allocator,
  vke_descriptor_pool_ptr& descriptor_pool, size_t frames_num,
  VkExtent2D const& target_extent, VkExtent2D const& swapchain_extent,
  vke_pipeline_rendering_create_info const& rendering_ci,
  vke_compiler_ptr const& compiler)
{
  vke_renderer_base::reinit_renderer(surface, device, allocator,
    descriptor_pool, frames_num, target_extent, swapchain_extent,
    rendering_ci, compiler);
  // compute pipelineを作る
  {
    vke_pipeline_compute::builder& cpb = m_b.b_pipeline_compute;
    auto const iter = m_shader_modules.find(VK_SHADER_STAGE_COMPUTE_BIT);
    VKE_ASSERT(iter != m_shader_modules.end());
    cpb.m_shader_module = iter->second;
    m_pipeline_compute = std::make_shared<vke_pipeline_compute>(device,
      m_pipeline_layout, cpb);
  }
}

void
vke_renderer_compute::rendering_draw(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  {
    #ifdef VKE_RENDERER_COMPUTE_DEBUG_DISPATCH
    VKE_LOG_TRACE("vke_renderer_compute: rendering_draw frame_idx=",
      frame_idx, "m_pipeline_compute=", m_pipeline_compute != nullptr);
    #endif
    command_savelist.add(std::make_unique<vke_cmd_bind_pipeline>(
      VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline_compute));
  }
  auto& pfrd = m_per_frame_data[frame_idx];
  {
    command_savelist.add(std::make_unique<vke_cmd_bind_descriptor_sets>(
      VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline_layout,
      pfrd.m_descset, 0, false, 0));
  }
  std::array<uint32_t, 3> const grcnt = m_b.m_group_count->get_group_count();
  if (grcnt[0] == 0 && grcnt[1] == 0 && grcnt[2] == 0) {
    return;
  }
  auto cmd = std::make_unique<vke_cmd_dispatch>(
    grcnt[0], grcnt[1], grcnt[2]);
  #ifdef VKE_RENDERER_COMPUTE_DEBUG_DISPATCH
  VKE_LOG_TRACE("vke_renderer_compute: dispatch",
    "savelist=", &command_savelist,
    "cmdptr=", cmd.get(), "descseet=", pfrd.m_descset->get(),
    "group count=",
    grcnt[0], ", ", grcnt[1], ", ", grcnt[2]);
  #endif
  command_savelist.add(std::move(cmd));
}

std::array<uint32_t, 3>
vke_group_count_from_buffer::get_group_count() const noexcept
{
  size_t cnt = m_resource->get_latest_record_count();
  if (m_ceiling) {
    cnt += (1u << m_shift_right) - 1u;
  }
  cnt >>= m_shift_right;
  #if 0
  VKE_LOG_TRACE("vke_group_count_from_buffer: record count=", cnt,
    "shift right=", m_shift_right);
  #endif
  std::array<uint32_t, 3> ret = { static_cast<uint32_t>(cnt), 1u, 1u };
  return ret;
}
