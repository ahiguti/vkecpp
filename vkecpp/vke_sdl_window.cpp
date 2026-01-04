#include <vkecpp/vke_sdl_window.hpp>

vke_sdl_init::vke_sdl_init()
{
  auto p = &vkGetInstanceProcAddr;
  SDL_Log("vkGetInstanceProcAddr %p", (void *)p);
}

vke_sdl_init::~vke_sdl_init()
{
  VKE_LOG_TRACE("~vke_sdl_init");
  SDL_Quit();
}

vke_sdl_window::vke_sdl_window(vke_sdl_init_ptr const& sdl_init,
  builder const& b0)
  : dep_sdl_init(sdl_init), b(b0)
{
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
  m_sdl_window = SDL_CreateWindow("vulkantest", b.m_width, b.m_height,
    b.m_flags);
  if (m_sdl_window == nullptr) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n",
      SDL_GetError());
    throw std::runtime_error("vke_sdl_window " +
      std::string(SDL_GetError()));
  }
}

vke_sdl_window::~vke_sdl_window()
{
  if (m_sdl_window != nullptr) {
    SDL_DestroyWindow(m_sdl_window);
  }
}

vke_surface_sdl::vke_surface_sdl(vke_instance_ptr const& instance,
  vke_sdl_window_ptr const& sdl_window)
  : dep_instance(instance), dep_sdl_window(sdl_window)
{
  VKE_CHECK_SDL(SDL_Vulkan_CreateSurface(dep_sdl_window->get(),
    instance->get(), nullptr, &m_vk_surface));
}

vke_surface_sdl::~vke_surface_sdl()
{
  vkDestroySurfaceKHR(dep_instance->get(), m_vk_surface, nullptr);
}

VkExtent2D
vke_surface_sdl::query_extent_impl() const noexcept
{
  VkExtent2D extent = { };
  int width = 0, height = 0;
  SDL_GetWindowSizeInPixels(dep_sdl_window->get(), &width, &height);
  extent.width = static_cast<uint32_t>(width);
  extent.height = static_cast<uint32_t>(height);
  return extent;
}

HWND vke_sdl_window_get_hwnd(SDL_Window *window)
{
  #ifdef VKE_TARGET_WINDOWS
  HWND const hwnd = (HWND)SDL_GetPointerProperty(
    SDL_GetWindowProperties(window),
    SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
  return hwnd;
  #endif
  return nullptr;
}

HMONITOR vke_sdl_window_get_monitor(SDL_Window *window)
{
  #ifdef VKE_TARGET_WINDOWS
  HWND hwnd = vke_sdl_window_get_hwnd(window);
  if (hwnd == nullptr) {
    return nullptr;
  }
  return MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
  #else
  return nullptr;
  #endif
}

std::vector<std::string>
vke_sdl_window::get_required_extensions() const
{
  uint32_t ext_count = 0;
  char const *const *extensions = SDL_Vulkan_GetInstanceExtensions(&ext_count);
  std::vector<std::string> extensions_str;
  for (uint32_t i = 0; i < ext_count; ++i) {
    extensions_str.push_back(extensions[i]);
    VKE_LOG_DEBUG("SDL_Vulkan_GetInstanceExtensions ", ext_count, ", ",
      extensions[i]);
  }
  return extensions_str;
}
