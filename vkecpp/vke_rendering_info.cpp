#include <vkecpp/vke_rendering_info.hpp>

vke_cmd_begin_render_pass::vke_cmd_begin_render_pass(VkRenderPass render_pass,
  VkFramebuffer framebuffer, VkRect2D const& render_area,
  std::vector<VkClearValue> clear_values)
  : m_render_pass(render_pass), m_framebuffer(framebuffer),
    m_render_area(render_area), m_clear_values(std::move(clear_values))
{
  VKE_ASSERT(m_render_pass != VK_NULL_HANDLE);
  VKE_ASSERT(m_framebuffer != VK_NULL_HANDLE);
}

void
vke_cmd_begin_render_pass::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  VkRenderPassBeginInfo bi = { };
  bi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  bi.renderPass = m_render_pass;
  bi.framebuffer = m_framebuffer;
  bi.renderArea = m_render_area;
  bi.clearValueCount = static_cast<uint32_t>(m_clear_values.size());
  bi.pClearValues = m_clear_values.data();
  vkCmdBeginRenderPass(command_buffer->get(), &bi,
    VK_SUBPASS_CONTENTS_INLINE);
}

void
vke_cmd_end_render_pass::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
  vkCmdEndRenderPass(command_buffer->get());
}

void
vke_rendering_info::set_color_depth(
  vke_image_view_ptr const *color_image_view, size_t num_color_image_view,
  vke_image_view_ptr const& depth_image_view)
{
  for (size_t i = 0; i < num_color_image_view; ++i) {
    auto const& civ = color_image_view[i];
    m_color_attachments.push_back({ });
    vke_rendering_attachment_info& color_attach =
      m_color_attachments.back();
    color_attach.m_image_view = civ;
    color_attach.m_attachment_info.imageLayout =
      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color_attach.m_attachment_info.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color_attach.m_attachment_info.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color_attach.m_attachment_info.clearValue.color =
      { .float32 = { 0.0, 0.0, 0.0, 1.0 } };
  }
  if (depth_image_view != nullptr) {
    vke_rendering_attachment_info& depth_attach = m_depth_attachment;
    depth_attach.m_image_view = depth_image_view;
    depth_attach.m_attachment_info.imageLayout =
      VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth_attach.m_attachment_info.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth_attach.m_attachment_info.storeOp =
      VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth_attach.m_attachment_info.clearValue.depthStencil = { 1.0, 0 };
  }
  VkExtent3D extent3d = { };
  if (num_color_image_view != 0) {
    extent3d = (*color_image_view)->dep_image->get_extent();
  } else {
    extent3d = depth_image_view->dep_image->get_extent();
  }
  m_rendering_info.renderArea =
    { {0, 0}, { extent3d.width, extent3d.height } };
  m_rendering_info.layerCount = 1;
  m_rendering_info.viewMask = 0;
}

vke_cmd_begin_rendering::vke_cmd_begin_rendering(vke_device_ptr const& device,
  vke_rendering_info const& rendering_info)
  : dep_device(device), m_rendering_info(rendering_info)
{
  auto& m_ri = m_rendering_info;
  auto prepare_rai = [&](vke_rendering_attachment_info& rai) {
    rai.m_attachment_info.sType =
      VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    rai.m_attachment_info.pNext = nullptr;
    rai.m_attachment_info.imageView = vke_get(rai.m_image_view);
    rai.m_attachment_info.resolveImageView =
      vke_get(rai.m_resolve_image_view);
  };
  for (auto& rai : m_ri.m_color_attachments) {
    prepare_rai(rai);
    m_color_attachments.push_back(rai.m_attachment_info);
  }
  prepare_rai(m_ri.m_depth_attachment);
  prepare_rai(m_ri.m_stencil_attachment);
  auto& m_riri = m_ri.m_rendering_info;
  m_riri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
  m_riri.pNext = nullptr;
  m_riri.colorAttachmentCount =
    static_cast<uint32_t>(m_color_attachments.size());
  m_riri.pColorAttachments = m_color_attachments.data();
  m_riri.pDepthAttachment =
    m_ri.m_depth_attachment.m_attachment_info.imageView
      != VK_NULL_HANDLE
    ? &m_ri.m_depth_attachment.m_attachment_info : nullptr;
}

void
vke_cmd_begin_rendering::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
#if 0 // defined(VKE_USE_KHR_DYNAMIC_RENDERING)
  auto fp = dep_device->get_fp_vkCmdBeginRenderingKHR();
  VKE_ASSERT(fp != nullptr);
  (*fp)(command_buffer->get(), &m_rendering_info.m_rendering_info);
#else
  vkCmdBeginRendering(command_buffer->get(),
    &m_rendering_info.m_rendering_info);
#endif
}

void
vke_cmd_end_rendering::operator ()(
  vke_command_buffer_ptr const& command_buffer) const
{
#if 0 // defined(VKE_USE_KHR_DYNAMIC_RENDERING)
  auto fp = dep_device->get_fp_vkCmdEndRenderingKHR();
  VKE_ASSERT(fp != nullptr);
  (*fp)(command_buffer->get());
#else
  vkCmdEndRendering(command_buffer->get());
#endif
}
