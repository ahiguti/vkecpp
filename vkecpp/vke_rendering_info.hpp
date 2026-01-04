#ifndef VKE_RENDERING_INFO_HPP
#define VKE_RENDERING_INFO_HPP

#include <vkecpp/vke_command.hpp>
#include <vkecpp/vke_resource_image_view.hpp>

struct vke_cmd_begin_render_pass : public vke_cmd_i {
  vke_cmd_begin_render_pass(VkRenderPass render_pass, VkFramebuffer framebuffer,
    VkRect2D const& render_area, std::vector<VkClearValue> clear_values)
  ;
  void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  VkRenderPass m_render_pass = VK_NULL_HANDLE;
  VkFramebuffer m_framebuffer = VK_NULL_HANDLE;
  VkRect2D m_render_area = { };
  std::vector<VkClearValue> m_clear_values = { };
};
typedef std::shared_ptr<vke_cmd_begin_render_pass> vke_cmd_begin_render_pass_ptr;

struct vke_cmd_end_render_pass : public vke_cmd_i {
  void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
};
typedef std::shared_ptr<vke_cmd_end_render_pass> vke_cmd_end_render_pass_ptr;

struct vke_rendering_attachment_info {
  VkRenderingAttachmentInfo m_attachment_info = { };
  vke_image_view_ptr m_image_view = { };
  vke_image_view_ptr m_resolve_image_view = { };
};

struct vke_rendering_info {
  VkRenderingInfo m_rendering_info = { };
  std::vector<vke_rendering_attachment_info> m_color_attachments = { };
  vke_rendering_attachment_info m_depth_attachment = { }; 
  vke_rendering_attachment_info m_stencil_attachment = { };
  void set_color_depth(
    vke_image_view_ptr const *color_image_view, size_t num_color_image_view,
    vke_image_view_ptr const& depth_image_view);
};

struct vke_cmd_begin_rendering : public vke_cmd_i {
  vke_cmd_begin_rendering(vke_device_ptr const& device,
    vke_rendering_info const& rendering_info)
  ;
  void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
  vke_device_ptr const dep_device = { };
private:
  vke_rendering_info m_rendering_info;
  std::vector<VkRenderingAttachmentInfo> m_color_attachments;
};
typedef std::shared_ptr<vke_cmd_begin_rendering> vke_cmd_begin_rendering_ptr;

struct vke_cmd_end_rendering : public vke_cmd_i {
  vke_cmd_end_rendering(vke_device_ptr const& device)
    : dep_device(device) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
  vke_device_ptr const dep_device = { };
};
typedef std::shared_ptr<vke_cmd_end_rendering> vke_cmd_end_rendering_ptr;

#endif

