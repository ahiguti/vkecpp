#ifndef VKE_BASE_HPP
#define VKE_BASE_HPP

/* Vulkan APIのRAII wrapper。
  方針:
    ・Vulkan APIレベルで可能なかぎりはメモリセーフになるようにする。
    ・Vulkanハンドルはvke_???の中にメンバとして持つ。一度割り当てられた
      生ハンドルを書き換えることはせず、std::shared_ptrで寿命管理する。
    ・RAII wrapperから生のVulkanハンドルを取得でき、Vulkan API関数を呼ぶ際に
      使える。
    ・Vulkanハンドルの指すオブジェクトより先に解放してはならないオブジェクト
      (たとえばVkDevice)は、vke_???内にVulkanハンドルより前にdep_???のような
      名前で強参照(カウント)を保持して、先に解放されないようにする。
    ・builderは値型で、Vk*CreateInfoなどを継承はせずにメンバとして持つ。
      CreateInfoのポインタにセットされた値は無視し、かわりにvectorなどで保持。
      メモリ安全性のため。sTypeとpNextはbuilderのコンストラクタではセットせず、
      Vulkan API関数に渡す直前にセットする。
    ・
*/

#pragma warning(disable: 26812 4819)

#ifdef _WIN32
  #ifndef NOMINMAX
  #define NOMINMAX
  #endif
  #include <windows.h>
#endif
#include <vector>
#include <array>
#include <functional>
#include <sstream>
#include <memory>
#include <mutex>

#define VK_ENABLE_BETA_EXTENSIONS
#ifdef _WIN32
  // full_screen_exclusiveを使うために必要だがvkbootstrapの新しいバージョンを
  // つかわないとコンパイルが通らないので注意。
  #ifndef VK_USE_PLATFORM_WIN32_KHR
  #define VK_USE_PLATFORM_WIN32_KHR
  #endif
#endif

#include <vulkan/vulkan.h> /* VulkanSDK */
#include <vma/vk_mem_alloc.h>

#ifdef ANDROID
  #define VKE_TARGET_ANDROID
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

#ifdef _WIN32
  #if defined(_DEBUG)
    #undef DEBUG
    #define DEBUG
  #else
    #undef NDEBUG
    #define NDEBUG
  #endif
#else
  #if !defined(NDEBUG)
    #undef DEBUG
    #define DEBUG
  #endif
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

struct noncopyable {
  noncopyable() noexcept { }
  noncopyable(noncopyable const&) = delete;
  noncopyable& operator =(noncopyable const&) = delete;
};

struct vke_global_lock : private noncopyable {
  vke_global_lock();
  ~vke_global_lock();
  static std::mutex global_mutex;
};

template <typename T, typename... Args> inline std::string
vke_concat(T arg, Args... args)
{
  std::stringstream ss;
  ss << arg;
  ((ss << " " << args), ...);
  return ss.str();
}

template <typename Tptr> inline auto 
vke_get(Tptr const& ptr) -> decltype(ptr->get())
{
  return ptr != nullptr ? ptr->get() : decltype(ptr->get())();
}

template <typename T> inline constexpr T
vke_align(T value, T ali)
{
  return (value + ali - 1u) & ~(ali - 1u);
}

#endif
