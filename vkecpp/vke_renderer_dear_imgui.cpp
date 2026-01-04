#include "vke_renderer_dear_imgui.hpp"

uint32_t vke_dear_imgui::use_count = 0;
uint32_t vke_dear_imgui::created_count = 0;

vke_dear_imgui::vke_dear_imgui(builder const& b)
  : m_b(b)
{
  VKE_VERIFY(use_count == 0,
    "vke_dear_imgui: only one instance can be created at a time", 0);
  ++use_count;
  ++created_count;
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  if (created_count == 1) {
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    // ImGui::StyleColorsLight();
    if (m_b.m_ui_scale_factor != 0.0) {
      ImGui::GetStyle().ScaleAllSizes(m_b.m_ui_scale_factor);
    }
    if (m_b.m_font_scale_factor != 0.0) {
      io.Fonts->Clear();
      ImFontConfig fontconfig = {};
      fontconfig.SizePixels = 13.0f * m_b.m_font_scale_factor;
      io.Fonts->AddFontDefault(&fontconfig);
    }
  }

  ImGui_ImplSDL3_InitForVulkan(m_b.m_surface->get_raw_sdl_window());

  ImGui_ImplVulkan_InitInfo& ini = m_b.b_imgui;
  ini.Instance = m_b.m_device->dep_instance->get();
  ini.PhysicalDevice = m_b.m_device->get_phy();
  ini.Device = m_b.m_device->get();
  ini.QueueFamily = m_b.m_device->get_graphics_queue().m_family_index;
  ini.Queue = m_b.m_device->get_graphics_queue().m_queue;
  ini.DescriptorPool = nullptr;
  ini.MinImageCount = m_b.m_min_image_count;
  ini.ImageCount = ini.MinImageCount;
  ini.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
  auto& rci = m_b.m_pipeline_rendering_ci;
  if (rci.m_render_pass != nullptr) {
    ini.UseDynamicRendering = false;
    ini.PipelineInfoMain.RenderPass = rci.m_render_pass->get();
    ini.PipelineInfoMain.Subpass = rci.m_subpass;
  } else {
    ini.UseDynamicRendering = true;
    ini.PipelineInfoMain.PipelineRenderingCreateInfo = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
      .pNext = nullptr,
      .colorAttachmentCount = static_cast<uint32_t>(
        rci.m_color_attachment_formats.size()),
      .pColorAttachmentFormats = rci.m_color_attachment_formats.data(),
      .depthAttachmentFormat = rci.ci.depthAttachmentFormat,
      .stencilAttachmentFormat = rci.ci.stencilAttachmentFormat,
    };
  }
  ini.PipelineCache = VK_NULL_HANDLE;
  ini.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE;
  ini.Allocator = nullptr;
  ini.CheckVkResultFn = nullptr;
  // auto& rci = m_b.m_pipeline_rendering_ci;
  // #ifndef VKE_VULKAN_1_2
  /*
  ini.PipelineRenderingCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
    .pNext = nullptr,
    .colorAttachmentCount = static_cast<uint32_t>(
      rci.m_color_attachment_formats.size()),
    .pColorAttachmentFormats = rci.m_color_attachment_formats.data(),
    .depthAttachmentFormat = rci.ci.depthAttachmentFormat,
    .stencilAttachmentFormat = rci.ci.stencilAttachmentFormat,
  };
  */
  // #endif

  ImGui_ImplVulkan_LoadFunctions(0, [](const char* function_name, void* user_data) {
    return vkGetInstanceProcAddr(reinterpret_cast<VkInstance>(user_data), function_name);
  }, m_b.m_device->dep_instance->get());

  ImGui_ImplVulkan_Init(&ini);
  VKE_LOG_INFO("vke_dear_imgui: initialized min_image_count=",
    ini.MinImageCount, "image_count=", ini.ImageCount);

#if 0
  {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplayFramebufferScale = ImVec2(2.0, 2.0);
  }
#endif
}

vke_dear_imgui::~vke_dear_imgui()
{
  VKE_VERIFY(use_count == 1,
    "vke_dear_imgui: use_count must be 1 at destruction", 0);
  --use_count;
  m_b.m_device->wait_idle();
  ImGui_ImplVulkan_Shutdown();
  ImGui_ImplSDL3_Shutdown();
}

void
vke_dear_imgui::begin_frame()
{
  ImGui_ImplVulkan_NewFrame();
  ImGui_ImplSDL3_NewFrame();
  ImGui::NewFrame();
}

void
vke_dear_imgui::end_frame()
{
  ImGui::Render();
}

void
vke_dear_imgui::render(vke_command_buffer_ptr const& command_buffer)
{
  ImDrawData* draw_data = ImGui::GetDrawData();
  ImGui_ImplVulkan_RenderDrawData(draw_data, command_buffer->get());
}

void
vke_cmd_draw_dear_imgui::operator()(
  vke_command_buffer_ptr const& command_buffer) const
{
  if (m_dear_imgui != nullptr) {
    m_dear_imgui->render(command_buffer);
  }
}

void
vke_renderer_dear_imgui::reinit_renderer(vke_surface_ptr const& surface,
  vke_device_ptr& device, vke_allocator_ptr& allocator,
  vke_descriptor_pool_ptr& descriptor_pool, size_t frames_num,
  VkExtent2D const& target_extent, VkExtent2D const& swapchain_extent,
  vke_pipeline_rendering_create_info const& rendering_ci,
  vke_compiler_ptr const& compiler)
{
  m_dear_imgui = nullptr;
  m_b.b_imgui.m_surface = surface;
  m_b.b_imgui.m_device = device;
  m_b.b_imgui.m_pipeline_rendering_ci = rendering_ci;
  m_dear_imgui = std::make_shared<vke_dear_imgui>(m_b.b_imgui);
}

void
vke_renderer_dear_imgui::rendering_draw(size_t frame_index,
  vke_command_savelist_add_i& command_savelist)
{
  command_savelist.add(
    std::make_unique<vke_cmd_draw_dear_imgui>(m_dear_imgui));
}

bool
vke_renderer_dear_imgui::show_imgui(bool v)
{
  bool const r = (m_dear_imgui != nullptr);
  if (v && m_dear_imgui == nullptr) {
    m_dear_imgui = std::make_shared<vke_dear_imgui>(m_b.b_imgui);
  } else if (!v && m_dear_imgui != nullptr) {
    m_dear_imgui = nullptr;
  }
  return r;
}
