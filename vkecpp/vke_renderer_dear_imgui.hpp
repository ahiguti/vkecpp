#ifndef VKE_RENDERER_DEAR_IMGUI_HPP
#define VKE_RENDERER_DEAR_IMGUI_HPP

#define IMGUI_DEFINE_MATH_OPERATORS

#include <vkecpp/vke_sdl_window.hpp>
#include <vkecpp/vke_renderer.hpp>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>
#include <imgui_stdlib.h>

#ifdef VKE_DEAR_IMGUI_IMPLELMENTATION
#include <imgui.cpp>
#include <imgui_demo.cpp>
#include <imgui_draw.cpp>
#include <imgui_tables.cpp>
#include <imgui_widgets.cpp>
#include <imgui_stdlib.cpp>
#include <imgui_impl_vulkan.cpp>
#include <imgui_impl_sdl3.cpp>
#endif

struct vke_dear_imgui : private noncopyable {
  struct builder {
    vke_surface_ptr m_surface = { };
    vke_device_ptr m_device = { };
    ImGui_ImplVulkan_InitInfo b_imgui = { };
    uint32_t m_min_image_count = 3; /* swapchain image数変更するとこれも変更
      する必要があるので注意 */
    float m_ui_scale_factor /* 0.0以外にセットするとUIのスケーリングを
      設定する */
      #ifdef VKE_TARGET_ANDROID
      = 3.0;
      #else
      = 0.0;
      #endif
    float m_font_scale_factor /* 0.0以外にセットするとフォントのスケー
      リングを設定する */
      #ifdef VKE_TARGET_ANDROID
      = 3.0;
      #else
      = 0.0;
      #endif
    vke_pipeline_rendering_create_info m_pipeline_rendering_ci = { };
  };
  vke_dear_imgui(builder const& b);
  bool process_event(SDL_Event const& event) {
    return ImGui_ImplSDL3_ProcessEvent(&event);
  }
  void begin_frame();
  void end_frame();
  void render(vke_command_buffer_ptr const& command_buffer);
  ~vke_dear_imgui();
private:
  builder m_b = { };
  ImGui_ImplVulkanH_Window m_impl_window = { };
  static uint32_t use_count; // 一つしか作成できないようにする
  static uint32_t created_count; // これまでに作成されたインスタンスの数
};
typedef std::shared_ptr<vke_dear_imgui> vke_dear_imgui_ptr;

struct vke_cmd_draw_dear_imgui : public vke_cmd_i {
  vke_cmd_draw_dear_imgui(vke_dear_imgui_ptr const& dear_imgui)
    : m_dear_imgui(dear_imgui) {
  }
  virtual void operator()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  vke_dear_imgui_ptr const m_dear_imgui = { };
};
typedef std::unique_ptr<vke_cmd_draw_dear_imgui> vke_cmd_draw_dear_imgui_ptr;

struct vke_renderer_dear_imgui : public vke_renderer_i {
  struct builder {
    vke_dear_imgui::builder b_imgui = { };
  };
  vke_renderer_dear_imgui(builder const& b) : m_b(b) { }
  virtual void reinit_renderer(vke_surface_ptr const& surface,
    vke_device_ptr& device, vke_allocator_ptr& allocator,
    vke_descriptor_pool_ptr& descriptor_pool, size_t frames_num,
    VkExtent2D const& target_extent, VkExtent2D const& swapchain_extent,
    vke_pipeline_rendering_create_info const& rendering_ci,
    vke_compiler_ptr const& compiler) override;
  virtual void top_of_commands(size_t frame_idx, bool top_of_frame)
    override { }
  virtual void transfer_data(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) override { }
  virtual void rendering_prepare(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) override { }
  virtual void rendering_draw(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) override;
  vke_dear_imgui_ptr const& get_dear_imgui() const noexcept {
    return m_dear_imgui;
  }
  bool show_imgui(bool v);
private:
  builder m_b = { };
  vke_dear_imgui_ptr m_dear_imgui = { };
};
typedef std::shared_ptr<vke_renderer_dear_imgui> vke_renderer_dear_imgui_ptr;

#endif

