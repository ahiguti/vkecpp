#ifndef VKE_RENDERER_GRAPHICS_HPP
#define VKE_RENDERER_GRAPHICS_HPP

#include <vkecpp/vke_renderer.hpp>
#include <vkecpp/vke_pipeline_graphics.hpp>

struct vke_renderer_graphics : public vke_renderer_base {
  struct builder {
    struct vertex_and_instance {
      // インデックスバッファ。nullptrのときはindexを使わない描画。
      vke_resource_ptr m_index = { };
      // 頂点バッファ。nullptrは不可。
      vke_resource_ptr m_vertex = { };
      // インスタンスデータ。nullptrのときはインスタンスデータを使わない描画。
      vke_resource_ptr m_instance = { };
    };
    std::vector<vke_resource_ptr> m_descriptor_bindings;
    std::vector<vke_pod_value_ptr> m_push_constants;
    std::vector<vke_shader_source_ptr> m_shaders;
    // 頂点データとインスタンスデータ。大きさはオブジェクト種類の数。
    std::vector<vertex_and_instance> m_vertex_instance = { };
    // パイプラインのbuilder。
    vke_pipeline_graphics::builder b_pipeline_graphics = { };
  };
  // コンストラクタ。nameはデバッグ用の名前。
  vke_renderer_graphics(std::string const& name, builder const& b);
private:
  builder m_b = { };
  vke_pipeline_graphics_ptr m_pipeline_graphics = { };
private:
  virtual std::vector<vke_resource_ptr> const& get_descriptor_bindings()
    const noexcept override { return m_b.m_descriptor_bindings; }
  virtual std::vector<vke_pod_value_ptr> const& get_push_constants()
    const noexcept override { return m_b.m_push_constants; }
  virtual std::vector<vke_shader_source_ptr> const& get_shaders()
    const noexcept override { return m_b.m_shaders; }
  virtual void reinit_renderer(vke_surface_ptr const& surface,
    vke_device_ptr& device, vke_allocator_ptr& allocator,
    vke_descriptor_pool_ptr& descriptor_pool, size_t frames_num,
    VkExtent2D const& target_extent, VkExtent2D const& swapchain_extent,
    vke_pipeline_rendering_create_info const& rendering_ci,
    vke_compiler_ptr const& compiler)
    override;
  virtual void top_of_commands(size_t frame_idx, bool top_of_frame)
    override;
  virtual void transfer_data(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) override;
  virtual void rendering_prepare(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) override;
  virtual void rendering_draw(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
};
typedef std::shared_ptr<vke_renderer_graphics> vke_renderer_graphics_ptr;

#endif
