#ifndef VKE_FORMAT_HPP
#define VKE_FORMAT_HPP

#include <vkecpp/vke_base.hpp>

constexpr inline uint32_t vke_format_size(VkFormat format)
{
  switch (format) {
    case VK_FORMAT_R32G32B32A32_SFLOAT: return 16;
    case VK_FORMAT_R32G32B32_SFLOAT: return 12;
    case VK_FORMAT_R32G32_SFLOAT: return 8;
    case VK_FORMAT_R32_SFLOAT: return 4;
    case VK_FORMAT_R8G8B8A8_UNORM: return 4;
    case VK_FORMAT_R8G8B8A8_SRGB: return 4;
    case VK_FORMAT_R8G8B8_UNORM: return 3;
    case VK_FORMAT_R8G8B8_SRGB: return 3;
    case VK_FORMAT_R8G8_UNORM: return 2;
    case VK_FORMAT_R8G8_SRGB: return 2;
    case VK_FORMAT_R8_UNORM: return 1;
    case VK_FORMAT_R8_SRGB: return 1;
    case VK_FORMAT_R16G16B16A16_SFLOAT: return 8;
    case VK_FORMAT_R16G16B16_SFLOAT: return 6;
    case VK_FORMAT_R16G16_SFLOAT: return 4;
    case VK_FORMAT_R16_SFLOAT: return 2;
    case VK_FORMAT_R16G16B16A16_UNORM: return 8;
    case VK_FORMAT_R16G16B16_UNORM: return 6;
    case VK_FORMAT_R16G16_UNORM: return 4;
    case VK_FORMAT_R16_UNORM: return 2;
    case VK_FORMAT_R16G16B16A16_UINT: return 8;
    case VK_FORMAT_R16G16B16_UINT: return 6;
    case VK_FORMAT_R16G16_UINT: return 4;
    case VK_FORMAT_R16_UINT: return 2;
    case VK_FORMAT_R32G32B32A32_UINT: return 16;
    case VK_FORMAT_R32G32B32_UINT: return 12;
    case VK_FORMAT_R32G32_UINT: return 8;
    case VK_FORMAT_R32_UINT: return 4;
    case VK_FORMAT_R32G32B32A32_SINT: return 16;
    case VK_FORMAT_R32G32B32_SINT: return 12;
    case VK_FORMAT_R32G32_SINT: return 8;
    case VK_FORMAT_R32_SINT: return 4;
    case VK_FORMAT_R16G16B16A16_SINT: return 8;
    case VK_FORMAT_R16G16B16_SINT: return 6;
    case VK_FORMAT_R16G16_SINT: return 4;
    case VK_FORMAT_R16_SINT: return 2;
    case VK_FORMAT_R8G8B8A8_UINT: return 4;
    case VK_FORMAT_R8G8B8_UINT: return 3;
    case VK_FORMAT_R8G8_UINT: return 2;
    case VK_FORMAT_R8_UINT: return 1;
    case VK_FORMAT_R8G8B8A8_SINT: return 4;
    case VK_FORMAT_R8G8B8_SINT: return 3;
    case VK_FORMAT_R8G8_SINT: return 2;
    case VK_FORMAT_R8_SINT: return 1;
    case VK_FORMAT_R8G8B8A8_SNORM: return 4;
    case VK_FORMAT_R8G8B8_SNORM: return 3;
    case VK_FORMAT_R8G8_SNORM: return 2;
    case VK_FORMAT_R8_SNORM: return 1;
    case VK_FORMAT_R16G16B16A16_SNORM: return 8;
    case VK_FORMAT_R16G16B16_SNORM: return 6;
    case VK_FORMAT_R16G16_SNORM: return 4;
    case VK_FORMAT_R16_SNORM: return 2;
    default:
      throw std::logic_error("vke_format_size: unknown format");
      return 0;
  }
}

#endif