#ifndef VKE_RENDER_PASS_HPP
#define VKE_RENDER_PASS_HPP

#include <vkecpp/vke_device.hpp>

struct vke_render_pass : private noncopyable {
  struct builder {
    std::vector<VkAttachmentDescription> m_attachments;
    std::vector<VkAttachmentReference> m_color_refs;
    bool m_has_depth = false;
    VkAttachmentReference m_depth_ref = { };
    VkSubpassDependency m_dependency = { };
  };
  vke_render_pass(vke_device_ptr const& device, builder const& b0);
  ~vke_render_pass();
  VkRenderPass get() const noexcept {
    return m_render_pass;
  }
  vke_device_ptr const dep_device = { };
private:
  builder m_b = { };
  VkRenderPass m_render_pass = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_render_pass> vke_render_pass_ptr;

#endif
