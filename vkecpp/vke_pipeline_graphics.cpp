#include <vkecpp/vke_pipeline_graphics.hpp>

vke_pipeline_graphics::vke_pipeline_graphics(vke_device_ptr const& device,
  vke_pipeline_layout_ptr const& layout, builder const& b0)
  : dep_device(device),
    dep_pipeline_layout(layout), m_b(b0) {
  {
    m_b.ci_vertex_input.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    m_b.ci_vertex_input.pNext = nullptr;
    m_b.ci_input_assembly.sType =
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    m_b.ci_input_assembly.pNext = nullptr;
    m_b.ci_rasterization.sType =
      VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    m_b.ci_rasterization.pNext = nullptr;
    m_b.ci_multisampling.sType =
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    m_b.ci_multisampling.pNext = nullptr;
    m_b.ci_color_blend.sType =
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    m_b.ci_color_blend.pNext = nullptr;
    m_b.ci_depth_stencil.sType =
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    m_b.ci_depth_stencil.pNext = nullptr;
  }
  {
    m_b.ci_vertex_input.vertexBindingDescriptionCount =
      static_cast<uint32_t>(m_b.m_vertex_input_bindings.size());
    m_b.ci_vertex_input.pVertexBindingDescriptions =
      m_b.m_vertex_input_bindings.data();
    m_b.ci_vertex_input.vertexAttributeDescriptionCount =
      static_cast<uint32_t>(m_b.m_vertex_input_attributes.size());
    m_b.ci_vertex_input.pVertexAttributeDescriptions =
      m_b.m_vertex_input_attributes.data();
  }
  std::vector<VkPipelineShaderStageCreateInfo> stages;
  for (auto const& sh: m_b.m_shader_stages) {
    stages.push_back({
      .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage = sh.m_stage,
      .module = sh.m_shader_module->get(),
      .pName = "main",
    });
  }
  VkPipelineViewportStateCreateInfo vsci = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
    .pNext = nullptr,
    .flags = 0,
    .viewportCount = 1,
    .pViewports = &m_b.m_viewport,
    .scissorCount = 1,
    .pScissors = &m_b.m_scissor,
  };
  {
    m_b.ci_color_blend.attachmentCount = static_cast<uint32_t>(
        m_b.m_color_blend_attachments.size());
    m_b.ci_color_blend.pAttachments = m_b.m_color_blend_attachments.data();
  }
  {
    /*
      depthTestを有効にするにはbuilderに以下のようにセットする
      ci_depth_stencil.depthTestEnable = VK_TRUE;
      ci_depth_stencil.depthWriteEnable = VK_TRUE;
      ci_depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    */
  }
  {
    m_b.ci_rendering.ci.sType =
      VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    m_b.ci_rendering.ci.pNext = nullptr;
    m_b.ci_rendering.ci.colorAttachmentCount = static_cast<uint32_t>(
        m_b.ci_rendering.m_color_attachment_formats.size());
    m_b.ci_rendering.ci.pColorAttachmentFormats =
        m_b.ci_rendering.m_color_attachment_formats.data();
  }
  {
    VkGraphicsPipelineCreateInfo pci = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .pNext = nullptr,
      .stageCount = static_cast<uint32_t>(stages.size()),
      .pStages = stages.data(),
      .pVertexInputState = &m_b.ci_vertex_input,
      .pInputAssemblyState = &m_b.ci_input_assembly,
      .pViewportState = &vsci,
      .pRasterizationState = &m_b.ci_rasterization,
      .pMultisampleState = &m_b.ci_multisampling,
      .pDepthStencilState = &m_b.ci_depth_stencil,
      .pColorBlendState = &m_b.ci_color_blend,
      .layout = dep_pipeline_layout->get(),
      .renderPass = vke_get(m_b.ci_rendering.m_render_pass),
      .subpass = m_b.ci_rendering.m_subpass,
    };
    if (pci.renderPass == VK_NULL_HANDLE) {
      pci.pNext = &m_b.ci_rendering.ci;
    }
    VKE_LOG_INFO("vkCreateGraphicsPipelines renderPass=", pci.renderPass,
      " pNext=", pci.pNext);
    VKE_CHECK_VK(vkCreateGraphicsPipelines(device->get(), VK_NULL_HANDLE, 1,
      &pci, nullptr, &m_pipeline));
  }
}

vke_pipeline_graphics::~vke_pipeline_graphics() {
  if (m_pipeline != VK_NULL_HANDLE) {
    vkDestroyPipeline(dep_device->get(), m_pipeline, nullptr);
  }
}
