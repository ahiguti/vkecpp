
#include <vkecpp/vke_framebuffer.hpp>

vke_framebuffer::vke_framebuffer(vke_device_ptr const& device,
  builder const& b0)
  : dep_device(device), dep_render_pass(b0.m_render_pass), m_b(b0)
{
  VkFramebufferCreateInfo fbci = { };
  fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
  fbci.renderPass = dep_render_pass->get();
  fbci.attachmentCount = static_cast<uint32_t>(m_b.m_attachments.size());
  fbci.pAttachments = m_b.m_attachments.data();
  fbci.width = m_b.m_extent.width;
  fbci.height = m_b.m_extent.height;
  fbci.layers = m_b.m_layers;

  VKE_CHECK_VK(vkCreateFramebuffer(dep_device->get(), &fbci, nullptr,
    &m_framebuffer));
}

vke_framebuffer::~vke_framebuffer()
{
  if (m_framebuffer != VK_NULL_HANDLE) {
    vkDestroyFramebuffer(dep_device->get(), m_framebuffer, nullptr);
  }
}