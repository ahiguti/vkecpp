
#ifndef VKE_FRAMEBUFFER_HPP
#define VKE_FRAMEBUFFER_HPP

#include <vkecpp/vke_render_pass.hpp>

struct vke_framebuffer : private noncopyable {
  struct builder {
    vke_render_pass_ptr m_render_pass = { };
    std::vector<VkImageView> m_attachments;
    VkExtent2D m_extent = { };
    uint32_t m_layers = 1;
  };
  vke_framebuffer(vke_device_ptr const& device, builder const& b0);
  ~vke_framebuffer();
  VkFramebuffer get() const noexcept {
    return m_framebuffer;
  }
  vke_device_ptr const dep_device = { };
  vke_render_pass_ptr const dep_render_pass = { };
private:
  builder m_b = { };
  VkFramebuffer m_framebuffer = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_framebuffer> vke_framebuffer_ptr;

#endif