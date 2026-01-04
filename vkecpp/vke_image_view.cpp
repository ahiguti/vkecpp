#include "vke_image_view.hpp"

vke_image_view::builder::builder()
{
  ci.flags = 0;
  ci.viewType = VK_IMAGE_VIEW_TYPE_2D;
}

vke_image_view::vke_image_view(vke_image_ptr const& image, builder const& b0)
  : dep_image(image)
{
  builder b = b0;
  b.ci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  b.ci.pNext = nullptr;
  b.ci.image = dep_image->get();
  if (b.ci.format == VK_FORMAT_UNDEFINED) {
    b.ci.format = dep_image->get_format();
  }
  if (b.ci.subresourceRange.aspectMask == 0) {
    b.ci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  }
  if (b.ci.subresourceRange.levelCount == 0) {
    b.ci.subresourceRange.levelCount = 1;
  }
  if (b.ci.subresourceRange.layerCount == 0) {
    b.ci.subresourceRange.layerCount = 1;
  }
  VKE_CHECK_VK(vkCreateImageView(dep_image->get_dep_device()->get(), &b.ci,
    nullptr, &m_image_view));
  VKE_LOG_DEBUG("vke_image_view VkImageView=", m_image_view,
      " dep VkImage=", dep_image->get(),
      " format=", b.ci.format);
}

vke_image_view::~vke_image_view()
{
  VKE_LOG_DEBUG("~vke_image_view VkImageView=", m_image_view,
    " dep VkImage=", dep_image->get());
  vkDestroyImageView(dep_image->get_dep_device()->get(), m_image_view,
    nullptr);
}
