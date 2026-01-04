#ifndef VKE_SDL_EVENT_LOOP_HPP
#define VKE_SDL_EVENT_LOOP_HPP

#include <vkecpp/vke_render_loop.hpp>
#include <vkecpp/vke_sdl_window.hpp>

// SDLのイベントループに関連する定型的な処理をおこなうクラス。キーイベントを
// 受け取ってフルスクリーンを切り替える処理を行う。Windowsではウインドウプロ
//シージャをフックして、最小化によるdevice lostを防ぐための処理を行う。
// WindowsではSetWindowLongPtr(..., GWLP_USERDATA, ...)を使うので、他の
// コードではこれを使わないように注意。
struct vke_sdl_event_loop : private noncopyable {
  struct builder {
    vke_instance::builder b_instance = { };
    vke_sdl_window::builder b_sdl_window = { };
    vke_render_loop::builder b_render_loop = { };
  };
  vke_sdl_event_loop(builder const& b);
  ~vke_sdl_event_loop();
  builder const& get_builder() const { return m_b; }
  vke_instance_ptr get_instance() const { return m_instance; }
  vke_sdl_window_ptr get_sdl_window() const { return m_sdl_window; }
  vke_render_loop_ptr get_render_loop() const { return m_render_loop; }
  bool poll_event(SDL_Event& ev);
  void draw();
private:
  builder m_b = { };
  vke_sdl_init_ptr m_sdl_init = { };
  vke_sdl_window_ptr m_sdl_window = { };
  vke_instance_ptr m_instance = { };
  vke_surface_ptr m_surface = { }; // androidのときだけnullになりうる
  VkExtent2D m_cur_extent = { };
  bool m_need_delayed_resize = false; // androidのデバイス回転のときに使う
  vke_render_loop_ptr m_render_loop = { }; // androidのときだけnullになりうる
  bool m_vke_wm_minimize_request = false; // 最小化が要求された
  bool m_vke_vk_stopped = false; // Vulkanの描画が停止した
  #ifdef VKE_TARGET_WINDOWS
  bool m_hook_wnd_proc = false;
  WNDPROC m_vke_prev_wnd_proc = { };
  static LRESULT CALLBACK vke_custom_wnd_proc(HWND hwnd, UINT msg,
    WPARAM wparam, LPARAM lparam);
  #endif
  bool process_window_event(SDL_Event const& ev);
  bool process_key_event(SDL_Event const& ev);
};
#endif
