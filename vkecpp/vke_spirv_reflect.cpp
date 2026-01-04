#include "vke_spirv_reflect.hpp"

vke_spirv_reflect_shader_module::vke_spirv_reflect_shader_module(
  std::vector<uint32_t> const& spirv_code)
{
  VKE_VERIFY(!spirv_code.empty(),
    "vke_spirv_reflect_shader_module: SPIR-V code cannot be empty", 0);
  SpvReflectResult res = spvReflectCreateShaderModule(
    spirv_code.size() * sizeof(uint32_t), spirv_code.data(), &m_module);
  VKE_VERIFY(res == SPV_REFLECT_RESULT_SUCCESS,
    "spvReflectCreateShaderModule", 0);
  uint32_t biinding_count = 0;
  spvReflectEnumerateDescriptorBindings(&m_module, &biinding_count, nullptr);
  m_descriptor_bindings.resize(biinding_count);
  res = spvReflectEnumerateDescriptorBindings(&m_module, &biinding_count,
    m_descriptor_bindings.data());
  VKE_VERIFY(res == SPV_REFLECT_RESULT_SUCCESS,
    "spvReflectEnumerateDescriptorBindings", 0);
  uint32_t push_constant_count = 0;
  spvReflectEnumeratePushConstantBlocks(&m_module, &push_constant_count,
    nullptr);
  m_push_constant_blocks.resize(push_constant_count);
  res = spvReflectEnumeratePushConstantBlocks(&m_module, &push_constant_count,
    m_push_constant_blocks.data());
  VKE_VERIFY(res == SPV_REFLECT_RESULT_SUCCESS,
    "spvReflectEnumeratePushConstantBlocks", 0);
}

vke_spirv_reflect_shader_module::~vke_spirv_reflect_shader_module()
{
  spvReflectDestroyShaderModule(&m_module);
}
