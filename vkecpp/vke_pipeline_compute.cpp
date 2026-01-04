#include <vkecpp/vke_pipeline_compute.hpp>

vke_pipeline_compute::vke_pipeline_compute(vke_device_ptr const& device,
  vke_pipeline_layout_ptr const& layout, builder const& b0)
  : dep_device(device),
    dep_pipeline_layout(layout), m_b(b0) {
  auto& b = m_b;
  VkComputePipelineCreateInfo& ci = b.ci;
  {
    VkPipelineShaderStageCreateInfo& shci = ci.stage;
    shci.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shci.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    shci.module = b.m_shader_module->get();
    shci.pName = "main";
  }
  {
    ci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    ci.pNext = nullptr;
    ci.layout = dep_pipeline_layout->get();
    VKE_CHECK_VK(vkCreateComputePipelines(device->get(),
      VK_NULL_HANDLE, 1, &ci, nullptr, &m_pipeline));
  }
}

vke_pipeline_compute::~vke_pipeline_compute() {
  if (m_pipeline != VK_NULL_HANDLE) {
    vkDestroyPipeline(dep_device->get(), m_pipeline, nullptr);
  }
}
