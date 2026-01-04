#ifndef VKE_INSTANCE_HPP
#define VKE_INSTANCE_HPP

#include <vkecpp/vke_compat.hpp>
#include <set>

#ifdef DEBUG
VKAPI_ATTR VkBool32 VKAPI_CALL
debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
  VkDebugUtilsMessageTypeFlagsEXT message_type,
  const VkDebugUtilsMessengerCallbackDataEXT* p_callback_data,
  void* p_user_data);
#endif

#ifdef VKE_TARGET_IOS
#include <MoltenVK/vk_mvk_moltenvk.h>
extern int vke_instance_proc_init;
#endif

struct vke_instance : private noncopyable {
  struct builder {
    struct layer_setting {
      std::string m_layer_name = { };
      std::string m_setting_name = { };
      VkLayerSettingTypeEXT m_type = { };
      std::vector<std::string> m_values = { };
    };
    VkApplicationInfo m_application_info = {
      .apiVersion = VKE_DEFAULT_VULKAN_VERSION,
    };
    std::string m_application_name = "vkecpp app";
    std::string m_engine_name = "vkecpp";
    std::set<std::string> m_extensions = { };
    std::set<std::string> m_layers = { };
    std::vector<layer_setting> m_layer_settings = {
      #if 0
      // TODO: 効いていない？
      #if defined(VKE_TARGET_IOS) || defined(VKE_TARGET_MACOS)
      {
        .m_layer_name = "MoltenVK",
        .m_setting_name = "MVK_CONFIG_USE_METAL_ARGUMENT_BUFFERS",
        .m_type = VK_LAYER_SETTING_TYPE_STRING_EXT,
        .m_values = { "0" },
      },
      #endif
      #endif
    };
  };
  vke_instance(builder const& b);
  ~vke_instance();
  VkInstance get() const { return m_instance; }
  builder const& get_builder() const { return m_b; }
private:
  builder m_b = { };
  VkInstance m_instance = { };
  VkDebugUtilsMessengerEXT m_debug_messenger = { };
};
typedef std::shared_ptr<vke_instance> vke_instance_ptr;
#endif
