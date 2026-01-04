#ifndef VKE_PIPELINE_HPP
#define VKE_PIPELINE_HPP

#include <vkecpp/vke_descriptor.hpp>
#include <vkecpp/vke_spirv_reflect.hpp>
#include <vkecpp/vke_render_pass.hpp>
#include <shaderc/shaderc.hpp>
#include <regex>
#include <set>

typedef std::shared_ptr<shaderc::Compiler> vke_compiler_ptr;

struct vke_pipeline_i : private noncopyable {
  virtual ~vke_pipeline_i() { }
  virtual VkPipeline get() const noexcept = 0;
};
typedef std::shared_ptr<vke_pipeline_i> vke_pipeline_ptr;

struct vke_pipeline_rendering_create_info {
  VkPipelineRenderingCreateInfo ci = {
    .viewMask = 0,
    .colorAttachmentCount = 0,
    .pColorAttachmentFormats = nullptr,
    .depthAttachmentFormat = VK_FORMAT_UNDEFINED,
    .stencilAttachmentFormat = VK_FORMAT_UNDEFINED,
  };
  std::vector<VkFormat> m_color_attachment_formats = { };
  // VKE_VULKAN_1_2 (Vulkan 1.2互換) の場合は dynamic rendering を使わず、
  // render pass を使ってパイプラインを作成する。
  vke_render_pass_ptr m_render_pass = { };
  uint32_t m_subpass = 0;
};

struct vke_shader_source {
  std::string m_filename = { };
  std::string m_source = { }; // 空ならファイルから読み込まれる
  shaderc_shader_kind m_shader_kind = { }; // 頂点シェーダ等
  shaderc::CompileOptions m_options = {
    [] {
      shaderc::CompileOptions opt;
      opt.SetSourceLanguage(shaderc_source_language_glsl);
      #ifdef DEBUG
      opt.SetGenerateDebugInfo();
      opt.SetOptimizationLevel(shaderc_optimization_level_zero);
      opt.SetGenerateDebugInfo();
      opt.AddMacroDefinition("SPIRV_DEBUG_FUNCTIONS");
      #else
      opt.SetGenerateDebugInfo();
      opt.SetOptimizationLevel(shaderc_optimization_level_performance);
      #endif
      return opt;
    }()
  };
};
typedef std::shared_ptr<vke_shader_source> vke_shader_source_ptr;

struct vke_shader_binding_info {
  uint32_t m_set = 0;
  uint32_t m_binding = 0;
  std::string m_name = { };
  VkDescriptorType m_type = { };
  bool m_readable = true;
  bool m_writable = false;
};

struct vke_shader_push_constant_block_info {
  std::string m_name = { };
  uint32_t m_offset = 0; // in bytes
  uint32_t m_size = 0; // in bytes
};

struct vke_shader_module : private noncopyable {
  vke_shader_module(vke_device_ptr const& device,
    std::vector<uint32_t> const& bin_spv, std::string const& fname,
    std::vector<vke_shader_binding_info> const& bindings,
    std::vector<vke_shader_push_constant_block_info> const& push_con_blocks);
  ~vke_shader_module();
  VkShaderModule get() const noexcept {
    return m_shader_module;
  }
  std::vector<vke_shader_binding_info> const& get_bindings() const noexcept {
    return m_bindings;
  }
  std::vector<vke_shader_push_constant_block_info> const&
  get_push_constant_blocks() const noexcept {
    return m_push_constant_blocks;
  }
  vke_device_ptr const dep_device = { };
  std::string const m_fname = { };
private:
  std::vector<vke_shader_binding_info> m_bindings = { };
  std::vector<vke_shader_push_constant_block_info> m_push_constant_blocks
    = { };
  VkShaderModule m_shader_module = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_shader_module> vke_shader_module_ptr;

std::string
vke_load_shader_source(std::string const& source_dir,
  std::string const& fname, std::set<std::string>& included_files)
;

vke_shader_module_ptr
vke_load_shader(std::string const& source, std::string const& source_dir,
  std::string const& fname, vke_device_ptr const& device,
  vke_compiler_ptr const& compiler, shaderc_shader_kind kind,
  shaderc::CompileOptions const& opt)
;

struct vke_pipeline_layout : private noncopyable {
  struct builder {
    VkPipelineLayoutCreateInfo ci = { };
    std::vector<vke_descriptor_set_layout_ptr> m_descset_layouts = { };
    std::vector<VkPushConstantRange> m_push_constants = { };
  };
  vke_pipeline_layout(vke_device_ptr const& device, builder&& b0);
  ~vke_pipeline_layout();
  VkPipelineLayout get() const noexcept {
    return m_pipeline_layout;
  }
  vke_device_ptr const dep_device = { };
private:
  builder m_b = { };
  VkPipelineLayout m_pipeline_layout = VK_NULL_HANDLE;
};
typedef std::shared_ptr<vke_pipeline_layout> vke_pipeline_layout_ptr;

#endif
