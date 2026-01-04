#include <vkecpp/vke_sdl_event_loop.hpp>

#include <chrono>
#include <thread>

#ifdef VKE_TARGET_WINDOWS
LRESULT CALLBACK vke_sdl_event_loop::vke_custom_wnd_proc(HWND hwnd, UINT msg,
  WPARAM wparam, LPARAM lparam)
{
  vke_sdl_event_loop *const self =
    (vke_sdl_event_loop*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
  if (self != nullptr && msg == WM_SYSCOMMAND) {
    if ((wparam & 0xfff0) == SC_MINIMIZE) {
      if (!self->m_vke_vk_stopped) {
        // Vulkanが動作中にSC_MINIMIZEが来たのでイベントを握り潰し、
        // vke_wm_minimizedフラグを立てる。このフラグが立っていたらVulkanは
        // 描画を止め、vke_vk_stoppedフラグを立て、その後もう一度
        // minimizeを発生させて実際に最小化する。
        self->m_vke_wm_minimize_request = true;
        VKE_LOG_INFO("sc_minimize (ignored)");
        return 0; // 最小化コマンドを無視
      } else {
        // すでにVulkan描画が停止しているので握りつぶさない
        VKE_LOG_INFO("sc_minimize");
        self->m_vke_wm_minimize_request = false;
      }
    }
  }
  return CallWindowProc(self->m_vke_prev_wnd_proc, hwnd, msg, wparam, lparam);
}
#endif

vke_sdl_event_loop::vke_sdl_event_loop(builder const& b)
  : m_b(b)
{
  m_sdl_init = std::make_shared<vke_sdl_init>();
  m_sdl_window = std::make_shared<vke_sdl_window>(m_sdl_init,
    m_b.b_sdl_window);
  for (auto const& ext : m_sdl_window->get_required_extensions()) {
    m_b.b_instance.m_extensions.insert(ext);
  }
  m_instance = std::make_shared<vke_instance>(m_b.b_instance);
  m_surface = std::make_shared<vke_surface_sdl>(m_instance, m_sdl_window);
  m_cur_extent = m_surface->query_extent();
  m_render_loop = std::make_shared<vke_render_loop>(
    m_instance, m_surface, m_b.b_render_loop);
  #ifdef VKE_TARGET_WINDOWS
  // SDLイベントのminimizedを受けたらVulkan描画を止めるのでは
  // 間に合わずにdevice lostが起きる可能性がある。それを避けるために、
  // 最初のSC_MINIMIZEイベントは握り潰し、描画を止め終わってから
  // もう一度minimizeを発生させる。
  HWND const hwnd = (HWND)SDL_GetPointerProperty(
    SDL_GetWindowProperties(m_sdl_window->get()),
    SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
  LONG_PTR ov = SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)this);
  if ((void *)ov != nullptr) {
    // すでにUSERDATAが使われているのでフックするのはやめておく。
    VKE_LOG_INFO("vke_sdl_main: SetWindowLongPtr failed");
      return;
  }
  m_hook_wnd_proc = true;
  m_vke_prev_wnd_proc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC,
    (LONG_PTR)vke_custom_wnd_proc); // ウインドウプロシージャをフック
  #endif
}

vke_sdl_event_loop::~vke_sdl_event_loop()
{
  VKE_LOG_INFO("~vke_sdl_event_loop");
  #ifdef VKE_TARGET_WINDOWS
  if (m_hook_wnd_proc) {
    HWND const hwnd = (HWND)SDL_GetPointerProperty(
      SDL_GetWindowProperties(m_sdl_window->get()),
      SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)m_vke_prev_wnd_proc);
    SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)nullptr);
  }
  #endif
}

bool
vke_sdl_event_loop::poll_event(SDL_Event& ev)
{
  // イベントがあったら処理したかどうかにかかわらずtrueを返す。
  if (SDL_PollEvent(&ev) == 0) {
    return false;
  }
  if (process_window_event(ev)) {
    return true;
  }
  if (process_key_event(ev)) {
    return true;
  }
  return true;
}

bool
vke_sdl_event_loop::process_window_event(SDL_Event const& ev)
{
  if (ev.type >= SDL_EVENT_WINDOW_FIRST && ev.type <= SDL_EVENT_WINDOW_LAST) {
    SDL_Window *const w = SDL_GetWindowFromID(ev.window.windowID);
    if (w == m_sdl_window->get()) {
      if (ev.type == SDL_EVENT_WINDOW_MINIMIZED ||
        ev.type == SDL_EVENT_WINDOW_HIDDEN) {
        VKE_LOG_DEBUG("sdl minimized or hidden");
        #ifdef VKE_TARGET_ANDROID
          if (m_render_loop != nullptr) {
            m_render_loop->wait_idle();
            m_render_loop = nullptr;
            m_surface = nullptr;
          }
        #else
          m_render_loop->set_minimized(true);
        #endif
        return true;
      } else if (ev.type == SDL_EVENT_WINDOW_RESTORED ||
        ev.type == SDL_EVENT_WINDOW_SHOWN) {
        VKE_LOG_DEBUG("sdl restored or shown");
        #ifdef VKE_TARGET_ANDROID
          /* androidだけはbackground-foregroundでsurfaceからつくり
            なおさなければならない。*/
          if (m_surface == nullptr || m_render_loop == nullptr) {
            m_surface = std::make_shared<vke_surface_sdl>(m_instance,
              m_sdl_window);
            m_render_loop = std::make_shared<vke_render_loop>(m_instance,
              m_surface, m_b.b_render_loop);
          }
        #else
          #ifdef VKE_TARGET_WINDOWS
            m_vke_vk_stopped = false;
            m_vke_wm_minimize_request = false;
          #endif
          m_render_loop->set_minimized(false);
        #endif
        return true;
      } else if (ev.window.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
        if (m_surface != nullptr) {
          VkExtent2D extent = m_surface->query_extent();
          VKE_LOG_DEBUG("sdl resized", ev.window.data1, ev.window.data2,
            extent.width, extent.height);
          if (m_render_loop != nullptr && !m_need_delayed_resize
            && (m_cur_extent.width != extent.width
              || m_cur_extent.height != extent.height)) {
            m_cur_extent = extent;
            m_render_loop->resized();
          }
        }
        return true;
      } else if (ev.window.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
        if (m_need_delayed_resize && m_render_loop != nullptr) {
          m_need_delayed_resize = false;
          m_render_loop->resized();
        }
      }
    }
  }
  if (ev.type == SDL_EVENT_DISPLAY_ORIENTATION) {
    // androidの回転のときに使う。focusを得たときにresizeする。
    // そのようにしないとimguiの描画がおかしくなる。
    #ifdef VKE_TARGET_ANDROID
    m_need_delayed_resize = true;
    #endif
  }
  if (m_vke_wm_minimize_request) {
    // windowsで描画が止まる前に最小化されてしまわないようにする処理。
    // 最小化コマンドを受け取ったがVulkan描画が未停止なので握りつぶ
    // されたときここに来る。
    m_render_loop->set_minimized(true); // Vulkan描画を停止する
    m_vke_wm_minimize_request = false;
    m_vke_vk_stopped = true;
    // もう一度最小化する。Vulkan描画は停止しているので今度は実際に最小化
    // される。
    SDL_MinimizeWindow(m_sdl_window->get());
  }
  return false;
}

bool
vke_sdl_event_loop::process_key_event(SDL_Event const& ev)
{
  if (ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) {
    if (m_render_loop == nullptr) {
      return true;
    }
    SDL_Window *const w = SDL_GetWindowFromID(ev.key.windowID);
    if (w == m_sdl_window->get()) {
      if (ev.key.scancode == SDL_SCANCODE_RETURN &&
        (ev.key.mod & (SDL_KMOD_RALT | SDL_KMOD_LALT)) != 0) {
        if (ev.type == SDL_EVENT_KEY_DOWN) {
          bool const v = !m_render_loop->get_fullscreen();
          SDL_SetWindowFullscreen(m_sdl_window->get(),
            v ? SDL_WINDOW_FULLSCREEN : 0);
          m_render_loop->set_fullscreen(v);
          return true;
        }
      }
    }
  }
  return false;
}

void
vke_sdl_event_loop::draw()
{
  if (m_render_loop) {
    m_render_loop->draw();
  } else {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
}
