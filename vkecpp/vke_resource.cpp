#include <vkecpp/vke_resource.hpp>

std::string
vke_resource_none::get_name() const
{
  return vke_concat("vke_resource_none@", std::hex,
    reinterpret_cast<uintptr_t>(this));
}

std::vector<VkFormat> const&
vke_resource_none::get_field_format() const
{
  static std::vector<VkFormat> empty = { };
  return empty;
}

std::vector<uint32_t> const&
vke_resource_none::get_field_offset() const
{
  static std::vector<uint32_t> empty = { };
  return empty;
}

std::vector<uint32_t> const&
vke_resource_none::get_field_size() const
{
  static std::vector<uint32_t> empty = { };
  return empty;
}
