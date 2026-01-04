#include <vkecpp/vke_pipeline.hpp>

vke_shader_module::vke_shader_module(vke_device_ptr const& device,
  std::vector<uint32_t> const& bin_spv, std::string const& fname,
  std::vector<vke_shader_binding_info> const& bindings,
  std::vector<vke_shader_push_constant_block_info> const& push_con_blocks)
  : dep_device(device), m_fname(fname), m_bindings(bindings),
    m_push_constant_blocks(push_con_blocks) {
  VkShaderModuleCreateInfo ci = { };
  ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  ci.codeSize = bin_spv.size() * sizeof(uint32_t); // in bytes
  ci.pCode = bin_spv.data();
  VKE_CHECK_VK(vkCreateShaderModule(device->get(), &ci, nullptr,
    &m_shader_module));
}

vke_shader_module::~vke_shader_module() {
  if (m_shader_module != VK_NULL_HANDLE) {
    vkDestroyShaderModule(dep_device->get(), m_shader_module, nullptr);
  }
}

vke_pipeline_layout::vke_pipeline_layout(vke_device_ptr const& device,
  builder&& b0)
  : dep_device(device), m_b(std::move(b0)) {
  std::vector<VkDescriptorSetLayout> descset_layouts(
    m_b.m_descset_layouts.size());
  for (size_t i = 0; i < m_b.m_descset_layouts.size(); ++i) {
    descset_layouts[i] = m_b.m_descset_layouts[i]->get();
  }
  m_b.ci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  m_b.ci.setLayoutCount = static_cast<uint32_t>(m_b.m_descset_layouts.size());
  m_b.ci.pSetLayouts = descset_layouts.data();
  m_b.ci.pushConstantRangeCount =
    static_cast<uint32_t>(m_b.m_push_constants.size());
  m_b.ci.pPushConstantRanges = m_b.m_push_constants.data();
  VKE_CHECK_VK(vkCreatePipelineLayout(device->get(), &m_b.ci, nullptr,
    &m_pipeline_layout));
}

vke_pipeline_layout::~vke_pipeline_layout() {
  if (m_pipeline_layout != VK_NULL_HANDLE) {
    vkDestroyPipelineLayout(dep_device->get(), m_pipeline_layout, nullptr);
  }
}

std::string
vke_load_shader_source(std::string const& source_dir,
  std::string const& fname, std::set<std::string>& included_files)
{
  std::string file_path = source_dir.empty()
    ? fname : source_dir + "/" + fname;
  std::string src = vke_load_file(file_path);
  std::string rstr;
  if (!included_files.empty()) {
    rstr = "#line 1 \"" + fname + "\"\n";
  } else {
    included_files.insert(fname);
  }
  std::istringstream iss(src);
  std::string line;
  size_t line_number = 1;
  bool skip = false;
  while (std::getline(iss, line)) {
    std::smatch match;
    if (std::regex_search(line, match,
      std::regex("^\\s*#\\s*include\\s+\"([^\"]+)\""))) {
      std::string const inc_fname = match[1].str();
      // メモ: castxmlが通らないのでfindを使う
      // if (included_files.contains(inc_fname)) {
      if (included_files.find(inc_fname) != included_files.end()) {
        continue;
      }
      std::string inc_src = vke_load_shader_source(source_dir, inc_fname,
        included_files);
      rstr += inc_src;
      rstr += "#line " + std::to_string(line_number + 1) + " \"" + fname +
        "\"\n";
    } else {
      rstr += line + "\n";
      ++line_number;
    }
  }
  return rstr;
}

vke_shader_module_ptr
vke_load_shader(std::string const& source, std::string const& source_dir,
  std::string const& fname, vke_device_ptr const& device,
  vke_compiler_ptr const& compiler, shaderc_shader_kind kind,
  shaderc::CompileOptions const& opt)
{
  std::set<std::string> included_files;
  std::string const src = source.empty()
    ? vke_load_shader_source(source_dir, fname, included_files) : source;
  shaderc::SpvCompilationResult res = compiler->CompileGlslToSpv(
    src.data(), src.size(), kind, fname.c_str(), "main", opt);
  std::string const estr = res.GetErrorMessage();
  if (!estr.empty()) {
    VKE_LOG_ERROR("vke_load_shader: ", estr);
    VKE_VERIFY(false, "vke_load_shader: shader compilation failed: " + estr,
      0);
  }
  std::string const wstr = res.GetNumWarnings() > 0
    ? " with " + std::to_string(res.GetNumWarnings()) + " warnings" : "";
  VKE_LOG_INFO("vke_load_shader: compiled shader ", fname, wstr);
  // SPIR-Vのバイナリ
  std::vector<uint32_t> const bin_spv(res.cbegin(), res.cend());
  // SPIR-Vのバイナリからデスクリプタバインディング情報を取得
  vke_spirv_reflect_shader_module reflect(bin_spv);
  std::vector<vke_shader_binding_info> biarr;
  std::vector<vke_shader_push_constant_block_info> pcbiarr;
  for (auto binding : reflect.get_descriptor_bindings()) {
    vke_shader_binding_info bi = {
      .m_set = binding->set,
      .m_binding = binding->binding,
      .m_name = binding->name ? binding->name : "",
      .m_readable = true,
      .m_writable = false,
    };
    switch (binding->descriptor_type) {
      case SpvReflectDescriptorType::
      SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
        bi.m_type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        break;
      case SpvReflectDescriptorType::
      SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
        bi.m_type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        bi.m_writable = true;
        if (binding->decoration_flags &
            SPV_REFLECT_DECORATION_NON_WRITABLE) {
          bi.m_writable = false;
        }
        break;
      case SpvReflectDescriptorType::
      SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
        bi.m_type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        break;
      case SpvReflectDescriptorType::
      SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
        bi.m_type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        bi.m_writable = true;
        if (binding->decoration_flags &
            SPV_REFLECT_DECORATION_NON_WRITABLE) {
          bi.m_writable = false;
        }
        break;
      case SpvReflectDescriptorType::
      SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
        bi.m_type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        break;
      default:
        VKE_LOG_ERROR("vke_load_shader: unsupported descriptor type ",
          binding->descriptor_type);
        abort();
    }
    VKE_LOG_DEBUG("vke_load_shader:", fname, "set", binding->set,
      "binding", binding->binding,
      "name", binding->name ? binding->name : "",
      "type", binding->descriptor_type, "readable", bi.m_readable,
      "writable", bi.m_writable);
    biarr.push_back(std::move(bi));
  }
  for (auto block : reflect.get_push_constant_blocks()) {
    vke_shader_push_constant_block_info pcbi = {
      .m_name = block->name ? block->name : "",
      .m_offset = block->offset,
      .m_size = block->size,
    };
    VKE_LOG_DEBUG("vke_load_shader: push constant block name",
      pcbi.m_name, "offset", pcbi.m_offset, "size", pcbi.m_size);
    pcbiarr.push_back(std::move(pcbi));
  }
  return std::make_shared<vke_shader_module>(device, bin_spv, fname,
    std::move(biarr), std::move(pcbiarr));
}
