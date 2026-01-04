#ifndef VKE_SDL_BASE_HPP
#define VKE_SDL_BASE_HPP

#include <vkecpp/vke_base.hpp>

#include <SDL3/SDL.h>
#include <sstream>

/* SDLのIOをラップする。インスタンスを同時アクセス不可。*/
struct vke_sdl_iostream : private noncopyable {
  vke_sdl_iostream(std::string const& filename, std::string const& mode);
  std::string read_all();
  ~vke_sdl_iostream();
  std::string const m_filename;
  SDL_IOStream *m_stream;
};

/* SDLのIOを使ってファイルを読み込む。スレッドセーフ。*/
std::string
vke_load_file(std::string const& filename, std::string const mode = "rb");

#define VKE_LOG(pri, ...) \
  do { \
    if (SDL_GetLogPriority(SDL_LOG_CATEGORY_APPLICATION) <= pri) { \
      SDL_LogMessage(SDL_LOG_CATEGORY_APPLICATION, pri, "%s", \
        vke_concat(__VA_ARGS__).c_str()); \
    } \
  } while (false)

#define VKE_LOG_ERROR(...) \
  VKE_LOG(SDL_LOG_PRIORITY_ERROR, __VA_ARGS__)
#define VKE_LOG_WARN(...) \
  VKE_LOG(SDL_LOG_PRIORITY_WARN, __VA_ARGS__)
#define VKE_LOG_INFO(...) \
  VKE_LOG(SDL_LOG_PRIORITY_INFO, __VA_ARGS__)
#define VKE_LOG_DEBUG(...) \
  VKE_LOG(SDL_LOG_PRIORITY_DEBUG, __VA_ARGS__)
#define VKE_LOG_TRACE(...) \
  VKE_LOG(SDL_LOG_PRIORITY_TRACE, __VA_ARGS__)

void
vke_set_log_priority(int v)
;

#endif

