#ifndef VKE_PIPELINE_GRAPHICS_HPP
#define VKE_PIPELINE_GRAPHICS_HPP

#include <vkecpp/vke_pipeline.hpp>

struct vke_pipeline_graphics : public vke_pipeline_i {
  struct builder {
    struct shader_stage {
      VkShaderStageFlagBits m_stage = { };
        // shader stageの種類を指定する。vertex, fragmentなど。
      vke_shader_module_ptr m_shader_module = { };
        // shader moduleのハンドルを保持する。
    };
    VkPipelineVertexInputStateCreateInfo ci_vertex_input = { };
      // 頂点シェーダに渡す属性(binding, location)を設定する。
    std::vector<VkVertexInputBindingDescription> m_vertex_input_bindings;
      // 頂点シェーダに渡す属性のbindingを指定する。
    std::vector<VkVertexInputAttributeDescription> m_vertex_input_attributes;
      // 頂点シェーダに渡す個々の属性のbinding, location, 型を指定する。
    VkPipelineInputAssemblyStateCreateInfo ci_input_assembly = {
      .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
      .primitiveRestartEnable = VK_FALSE,
    };
    VkPipelineRasterizationStateCreateInfo ci_rasterization = {
      .depthClampEnable = VK_FALSE,
      .rasterizerDiscardEnable = VK_FALSE,
      .polygonMode = VK_POLYGON_MODE_FILL,
      .cullMode = VK_CULL_MODE_BACK_BIT,
      .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
      .depthBiasEnable = VK_FALSE,
      .depthBiasConstantFactor = 0.0f,
      .depthBiasClamp = 0.0f,
      .depthBiasSlopeFactor = 0.0f,
      .lineWidth = 1.0f,
    };
    VkPipelineMultisampleStateCreateInfo ci_multisampling = {
      .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
      .sampleShadingEnable = VK_FALSE,
      .minSampleShading = 1.0f,
      .pSampleMask = nullptr,
      .alphaToCoverageEnable = VK_FALSE,
      .alphaToOneEnable = VK_FALSE,
    };
    VkPipelineColorBlendStateCreateInfo ci_color_blend = {
      .logicOpEnable = VK_FALSE,
      .logicOp = VK_LOGIC_OP_COPY,
    };
    std::vector<VkPipelineColorBlendAttachmentState> m_color_blend_attachments;
      // ci_color_blend.pAttachmentsにセットされる。
    VkPipelineDepthStencilStateCreateInfo ci_depth_stencil = {
      .depthTestEnable = VK_FALSE, /* デフォルトではdepth test無効 */
      .depthWriteEnable = VK_FALSE,
      .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
      .depthBoundsTestEnable = VK_FALSE,
      .stencilTestEnable = VK_FALSE,
      .minDepthBounds = 0.0f,
      .maxDepthBounds = 1.0f,
    };
    VkViewport m_viewport = {
      .x = 0.0f,
      .y = 0.0f,
      .width = 1024.0f,
      .height = 1024.0f,
      .minDepth = 0.0f,
      .maxDepth = 1.0f,
    };
    VkRect2D m_scissor = {
      .offset = {
        .x = 0,
        .y = 0,
      },
      .extent = {
        .width = 1024,
        .height = 1024,
      },
    };
    vke_pipeline_rendering_create_info ci_rendering = { };
      // 動的レンダリングの際にcolor/depth/stencilのフォーマットを指定する。
    std::vector<shader_stage> m_shader_stages;
      // 頂点シェーダ、フラグメントシェーダなどを保持する。
  };
  vke_pipeline_graphics(vke_device_ptr const& device,
    vke_pipeline_layout_ptr const& layout, builder const& b0);
  ~vke_pipeline_graphics();
  virtual VkPipeline get() const noexcept override {
    return m_pipeline;
  }
  vke_device_ptr const dep_device = { };
  vke_pipeline_layout_ptr const dep_pipeline_layout = { };
private:
  builder m_b = { };
  VkPipeline m_pipeline = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_pipeline_graphics> vke_pipeline_graphics_ptr;

#endif
