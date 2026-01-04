#ifndef VKE_RENDERER_COMPUTE_HPP
#define VKE_RENDERER_COMPUTE_HPP

#include <vkecpp/vke_renderer.hpp>
#include <vkecpp/vke_pipeline_compute.hpp>

struct vke_renderer_compute : public vke_renderer_base {
  struct group_count_i {
    virtual ~group_count_i() { }
    virtual std::array<uint32_t, 3> get_group_count() const noexcept = 0;
  };
  typedef std::shared_ptr<group_count_i> group_count_ptr;
  struct builder {
    std::vector<vke_resource_ptr> m_descriptor_bindings;
    std::vector<vke_pod_value_ptr> m_push_constants;
    std::vector<vke_shader_source_ptr> m_shaders;
    vke_pipeline_compute::builder b_pipeline_compute = { };
    group_count_ptr m_group_count = { };
  };
  vke_renderer_compute(std::string const& name, builder const& b);
private:
  builder m_b = { };
  vke_pipeline_compute_ptr m_pipeline_compute = { };
private:
  virtual std::vector<vke_resource_ptr> const& get_descriptor_bindings()
    const noexcept override { return m_b.m_descriptor_bindings; }
  virtual std::vector<vke_pod_value_ptr> const& get_push_constants()
    const noexcept override { return m_b.m_push_constants; }
  virtual std::vector<vke_shader_source_ptr> const& get_shaders()
    const noexcept override { return m_b.m_shaders; }
private:
  virtual void reinit_renderer(vke_surface_ptr const& surface,
    vke_device_ptr& device, vke_allocator_ptr& allocator,
    vke_descriptor_pool_ptr& descriptor_pool, size_t frames_num,
    VkExtent2D const& target_extent, VkExtent2D const& swapchain_extent,
    vke_pipeline_rendering_create_info const& rendering_ci,
    vke_compiler_ptr const& compiler)
    override;
  virtual void rendering_draw(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
};
typedef std::shared_ptr<vke_renderer_compute> vke_renderer_compute_ptr;

struct vke_group_count_from_buffer
  : public vke_renderer_compute::group_count_i
{
  vke_group_count_from_buffer(vke_resource_ptr const& resource,
    uint32_t shift_right, bool ceiling)
    : m_resource(resource), m_shift_right(shift_right), m_ceiling(ceiling) { }
  std::array<uint32_t, 3> get_group_count() const noexcept override;
  vke_resource_ptr const m_resource = { };
  uint32_t const m_shift_right = 0; // 右シフトする値。
  bool const m_ceiling = false;
};

#endif
