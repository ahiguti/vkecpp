#ifndef VKE_SURFACE_HPP
#define VKE_SURFACE_HPP

#include <vkecpp/vke_instance.hpp>

struct vke_surface_i {
  virtual ~vke_surface_i() = default;
  virtual VkSurfaceKHR get() const noexcept = 0;
  virtual VkExtent2D query_extent() const noexcept = 0;
  virtual HMONITOR get_monitor() const noexcept = 0;
    // Windows上で排他的フルスクリーンを使うときに必要。
  virtual SDL_Window *get_raw_sdl_window() const noexcept = 0;
    // imguiが必要なので用意。
};
typedef std::shared_ptr<vke_surface_i> vke_surface_ptr;

#endif
