#ifndef VKE_SDL_WINDOW_HPP
#define VKE_SDL_WINDOW_HPP

#include <vkecpp/vke_surface.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#define VKE_CHECK_SDL(x) \
  do { \
    int res = (x); \
    vke_throw_if(!(res), #x, SDL_GetError(), __FILE__, __LINE__); \
  } while (0)

struct vke_sdl_init : private noncopyable {
  vke_sdl_init();
  ~vke_sdl_init();
};
typedef std::shared_ptr<vke_sdl_init> vke_sdl_init_ptr;

struct vke_sdl_window : private noncopyable {
  struct builder {
    int m_width = 1280;
    int m_height = 720;
    Uint32 m_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN
      | SDL_WINDOW_HIGH_PIXEL_DENSITY;
  };
  vke_sdl_window(vke_sdl_init_ptr const& sdl_init, builder const& b0);
  ~vke_sdl_window();
  SDL_Window *get() const {
    return m_sdl_window;
  }
  std::vector<std::string> get_required_extensions() const;
  vke_instance_ptr const dep_instance;
private:
  vke_sdl_init_ptr dep_sdl_init;
  builder b;
  SDL_Window *m_sdl_window = { };
};
typedef std::shared_ptr<vke_sdl_window> vke_sdl_window_ptr;

HWND vke_sdl_window_get_hwnd(SDL_Window *window);

HMONITOR vke_sdl_window_get_monitor(SDL_Window *window);

struct vke_surface_sdl : public vke_surface_i {
  vke_surface_sdl(vke_instance_ptr const& instance,
    vke_sdl_window_ptr const& sdl_window)
  ;
  ~vke_surface_sdl();
  virtual VkSurfaceKHR get() const noexcept override {
    return m_vk_surface;
  }
  virtual VkExtent2D query_extent() const noexcept override
    { return query_extent_impl(); }
  virtual HMONITOR get_monitor() const noexcept override {
    return vke_sdl_window_get_monitor(dep_sdl_window->get());
  }
  virtual SDL_Window *get_raw_sdl_window() const noexcept override {
    return dep_sdl_window->get();
  }
  vke_instance_ptr const dep_instance;
  vke_sdl_window_ptr const dep_sdl_window;
private:
  VkExtent2D query_extent_impl() const noexcept;
  VkSurfaceKHR m_vk_surface = { };
};

#endif // VKE_SDL_WINDOW_HPP
