#ifndef VKE_SAMPLER_HPP
#define VKE_SAMPLER_HPP

#include <vkecpp/vke_device.hpp>

struct vke_sampler : private noncopyable {
  struct builder {
    VkSamplerCreateInfo ci = {
      .magFilter = VK_FILTER_LINEAR,
      .minFilter = VK_FILTER_LINEAR,
      .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
      .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
      .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
      .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
      .mipLodBias = 0.0f,
      .anisotropyEnable = VK_FALSE,
      .maxAnisotropy = 1.0f,
      .compareEnable = VK_FALSE,
      .compareOp = VK_COMPARE_OP_ALWAYS,
      .minLod = 0.0f,
      .maxLod = 0.0f, // mipmap無し
      .borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK,
    };
  };
  vke_sampler(vke_device_ptr const& dep_device, builder const& b0);
  ~vke_sampler();
  VkSampler get() const noexcept {
    return m_sampler;
  }
  vke_device_ptr const dep_device = { };
private:
  builder m_b;
  VkSampler m_sampler = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_sampler> vke_sampler_ptr;

#endif
