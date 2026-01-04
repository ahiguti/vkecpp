#ifndef VKE_SPIRV_REFLECT_HPP
#define VKE_SPIRV_REFLECT_HPP

#include <vkecpp/vke_compat.hpp>
#include "spirv_reflect.h"

struct vke_spirv_reflect_shader_module : private noncopyable {
  vke_spirv_reflect_shader_module(std::vector<uint32_t> const& spirv_code);
  std::vector<SpvReflectDescriptorBinding *> const& get_descriptor_bindings()
    const {
    return m_descriptor_bindings;
  }
  std::vector<SpvReflectBlockVariable *> const& get_push_constant_blocks()
    const {
    return m_push_constant_blocks;
  }
  ~vke_spirv_reflect_shader_module();
private:
  SpvReflectShaderModule m_module = { };
  std::vector<SpvReflectDescriptorBinding *> m_descriptor_bindings = { };
  std::vector<SpvReflectBlockVariable *> m_push_constant_blocks = { };
};

#endif
