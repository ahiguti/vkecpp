#ifndef VKE_PIPELINE_COMPUTE_HPP
#define VKE_PIPELINE_COMPUTE_HPP

#include <vkecpp/vke_pipeline.hpp>

struct vke_pipeline_compute : public vke_pipeline_i {
  struct builder {
    vke_shader_module_ptr m_shader_module = { };
      // シェーダ。VK_SHADER_STAGE_COMPUTE_BITのシェーダに限る。
    VkComputePipelineCreateInfo ci = { };
      // compute pipelineのcreate info
  };
  vke_pipeline_compute(vke_device_ptr const& device,
    vke_pipeline_layout_ptr const& layout, builder const& b0);
  ~vke_pipeline_compute();
  virtual VkPipeline get() const noexcept override {
    return m_pipeline;
  }
  vke_device_ptr const dep_device = { };
  vke_pipeline_layout_ptr const dep_pipeline_layout = { };
private:
  builder m_b = { };
  VkPipeline m_pipeline = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_pipeline_compute> vke_pipeline_compute_ptr;

#endif
