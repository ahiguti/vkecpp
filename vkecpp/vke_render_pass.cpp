#include <vkecpp/vke_render_pass.hpp>

vke_render_pass::vke_render_pass(vke_device_ptr const& device,
  builder const& b0)
  : dep_device(device), m_b(b0)
{
  VkSubpassDescription subpass = { };
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount =
    static_cast<uint32_t>(m_b.m_color_refs.size());
  subpass.pColorAttachments = m_b.m_color_refs.data();
  if (m_b.m_has_depth) {
    subpass.pDepthStencilAttachment = &m_b.m_depth_ref;
  }

  VkRenderPassCreateInfo rpci = { };
  rpci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  rpci.attachmentCount = static_cast<uint32_t>(m_b.m_attachments.size());
  rpci.pAttachments = m_b.m_attachments.data();
  rpci.subpassCount = 1;
  rpci.pSubpasses = &subpass;
  rpci.dependencyCount = 1;
  rpci.pDependencies = &m_b.m_dependency;

  VKE_CHECK_VK(vkCreateRenderPass(dep_device->get(), &rpci, nullptr,
    &m_render_pass));
}

vke_render_pass::~vke_render_pass()
{
  if (m_render_pass != VK_NULL_HANDLE) {
    vkDestroyRenderPass(dep_device->get(), m_render_pass, nullptr);
  }
}
