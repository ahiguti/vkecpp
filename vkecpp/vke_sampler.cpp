#include "vke_sampler.hpp"

vke_sampler::vke_sampler(vke_device_ptr const& dep_device, builder const& b0)
  : dep_device(dep_device), m_b(b0)
{
  m_b.ci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  m_b.ci.pNext = nullptr;
  VKE_CHECK_VK(vkCreateSampler(dep_device->get(), &m_b.ci, nullptr,
    &m_sampler));
  VKE_LOG_DEBUG("vke_sampler VkSampler=", m_sampler);
}

vke_sampler::~vke_sampler()
{
  if (m_sampler != VK_NULL_HANDLE) {
    VKE_LOG_DEBUG("~vke_sampler VkSampler=", m_sampler);
    vkDestroySampler(dep_device->get(), m_sampler, nullptr);
  }
}
