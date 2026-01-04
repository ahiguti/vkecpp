#ifndef VKE_COMPAT_HPP
#define VKE_COMPAT_HPP

#include <vkecpp/vke_base.hpp>
#include <vkecpp/vke_sdl_base.hpp>

// vkecppでassertion失敗の際に投げられる。
class vke_assertion_failure : public std::logic_error {
public:
  explicit vke_assertion_failure(std::string msg) : std::logic_error(msg) {}
};

#ifdef _WIN32
#define VKE_TARGET_WINDOWS
#endif
#ifdef ANDROID
#define VKE_TARGET_ANDROID
#endif
#if defined(__linux__) && !defined(VKE_TARGET_ANDROID)
#define VKE_TARGET_LINUX
  // Androidは含めない
#endif
#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#define VKE_TARGET_IOS
#endif
#if TARGET_OS_OSX
#define VKE_TARGET_MACOS
#endif
#endif

#if defined(VKE_TARGET_ANDROID) || defined(VKE_TARGET_IOS) \
  || defined(VKE_TARGET_MACOS)
// macOS/iOSではMoltenVKのバージョンによってはVulkan1.2までしか使えない。
// dynamic rendering拡張は使える。(が現在使っていない)
// #define VKE_VULKAN_1_2
#define VKE_DEFAULT_VULKAN_VERSION VK_API_VERSION_1_2
#define VKE_USE_KHR_DYNAMIC_RENDERING
#else
#define VKE_DEFAULT_VULKAN_VERSION VK_API_VERSION_1_3
#endif

#if !defined(DEBUG) && defined(_DEBUG)
#define DEBUG
#endif

#ifdef DEBUG
#define VKE_DEBUG(x) (x)
#define VKE_INFO(x) (x)
#else
#define VKE_DEBUG(x)
#define VKE_INFO(x) (x)
#endif

#ifndef _WIN32
typedef void *HMONITOR;
typedef void *HWND;
#endif

template <typename Tvalue> inline void
vke_throw_if(bool cond, const char *expr, Tvalue v, std::string const& file,
  int line)
{
  if (cond) {
    auto msg = vke_concat(expr, v, file, line);
    VKE_LOG_ERROR(msg);
    throw vke_assertion_failure(msg);
  }
}

inline std::string
vke_remove_dirname(std::string const& s)
{
  auto pos = s.rfind('/');
  return pos == std::string::npos ? s : s.substr(pos + 1);
}

#define VKE_CHECK_VK(x) \
  do { \
    VkResult _x = (x); \
    vke_throw_if(_x != VK_SUCCESS, #x, _x, __FILE__, __LINE__); \
  } while (0)
#define VKE_ASSERT(x) \
  do { \
    auto _x = (x); \
    vke_throw_if(!_x, #x, _x, __FILE__, __LINE__); \
  } while (0)
#define VKE_VERIFY(x, msg, val) \
  do { \
    auto _x = (x); \
    auto _msg = (msg); \
    auto _val = (val); \
    vke_throw_if(!_x, #x, _x, _msg, _val); \
  } while (0)

#ifndef VKE_ASSET_DIR
  #if defined(VKE_TARGET_IOS) || defined(VKE_TARGET_ANDROID)
  #define VKE_ASSET_DIR ""
  #else
  #define VKE_ASSET_DIR "../assets/"
  #endif
#endif
#ifdef VKE_TARGET_IOS
#define VKE_ASSET(name) vke_remove_dirname(name)
#else
#define VKE_ASSET(name) (VKE_ASSET_DIR name)
#endif

#endif
