#ifndef VKE_IMAGE_VIEW_HPP
#define VKE_IMAGE_VIEW_HPP

#include <vkecpp/vke_image.hpp>

// vke_image_viewは、イメージビューを表す型。vkImageViewが使用されている限り
// imageを無効化してはならないので、m_imageは変更できないようにしている。
struct vke_image_view : private noncopyable {
  struct builder {
    builder();
    VkImageViewCreateInfo ci = { };
  };
  vke_image_view(vke_image_ptr const& image, builder const& b0);
  ~vke_image_view();
  vke_image_ptr const dep_image = { };
  VkImageView get() const { return m_image_view; }
private:
  VkImageView m_image_view = { };
};
typedef std::shared_ptr<vke_image_view> vke_image_view_ptr;

#endif
