#include <vkecpp/vke_instance.hpp>
#include <iostream>

#ifdef VKE_TARGET_IOS
int vke_instance_proc_init = [] {
  setenv("MVK_CONFIG_USE_METAL_ARGUMENT_BUFFERS", "0", 1);
    // "0"にするとiPhoneXsでdescriptor bindingが誤動作する問題を回避する。
    // MoltenVK 1.3.0で確認。
  //setenv("MVK_CONFIG_DEBUG", "1", 1);
  //setenv("MVK_CONFIG_LOG_LEVEL", "4", 1);
  //setenv("MVK_CONFIG_PRESENTS_WITH_TRANSACTION_BOOL", "0", 1);
    // VK_PRESENT_MODE_MAILBOX_HKRを使えるようにする。 -> 効かない
  //setenv("MVK_CONFIG_SYNCHRONOUS_QUEUE_SUBMITS", "0", 1);
  //setenv("MVK_CONFIG_PREFILL_METAL_COMMAND_BUFFERS", "0", 1);
  return 0;
}();
#endif

#ifdef DEBUG
VKAPI_ATTR VkBool32 VKAPI_CALL
debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
  VkDebugUtilsMessageTypeFlagsEXT message_type,
  const VkDebugUtilsMessengerCallbackDataEXT* p_callback_data,
  void* p_user_data)
{
  VKE_LOG_DEBUG("debug_callback: validation layer: ",
    p_callback_data->pMessage);
  if ((message_severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
   != 0) {
    // abort();
  }
  return VK_FALSE;
}
#endif

vke_instance::vke_instance(builder const& b)
  : m_b(b)
{
  m_b.m_application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  m_b.m_application_info.pNext = nullptr;
  m_b.m_application_info.pApplicationName = m_b.m_application_name.c_str();
  m_b.m_application_info.pEngineName = m_b.m_engine_name.c_str();
  #if 1
  #ifdef VKE_VULKAN_1_2
  m_b.m_application_info.apiVersion = VK_API_VERSION_1_2;
  #else
  m_b.m_application_info.apiVersion = VK_API_VERSION_1_3;
  #endif
  #endif
  m_b.m_extensions.insert("VK_KHR_surface");
  #ifdef VKE_TARGET_MACOS
  // macOSとiOSではMoltenVKを使うが、macOSのときはMoltenVKを動的ロード、
  // iOSでは静的リンクする。動的ロードするときに以下の拡張が必要。
  m_b.m_extensions.insert(
    VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
  #endif
  #ifdef VKE_TARGET_WINDOWS
  // 排他フルスクリーンモードを使えるようにするために必要
  m_b.m_extensions.insert(
    VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
  #endif
  #ifdef VKE_TARGET_ANDROID
  m_b.m_extensions.insert("VK_KHR_android_surface");
  #endif
  #ifdef DEBUG
  // FIXME: 設定で有効化/無効化できるように
  m_b.m_extensions.insert(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
  m_b.m_layers.insert("VK_LAYER_KHRONOS_validation");
  #endif
  std::set<std::string> enabled_layers;
  {
    uint32_t layer_count = 0;
    VKE_CHECK_VK(vkEnumerateInstanceLayerProperties(&layer_count, nullptr));
    std::vector<VkLayerProperties> layer_properties(layer_count);
    VKE_CHECK_VK(vkEnumerateInstanceLayerProperties(
      &layer_count, layer_properties.data()));
    for (auto const& layer : layer_properties) {
      if (m_b.m_layers.find(layer.layerName) != m_b.m_layers.end()) {
        enabled_layers.insert(layer.layerName);
        VKE_LOG_INFO("Enabled layer: ", layer.layerName,
          " version: ", layer.specVersion);
      }
    }
    VKE_LOG_INFO("Enabled layers: ", enabled_layers.size());
  }

  // 利用可能な拡張機能を収集
  std::set<std::string> available_extensions;
  {
    uint32_t count = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> props(count);
    vkEnumerateInstanceExtensionProperties(nullptr, &count, props.data());
    for(const auto& p : props) available_extensions.insert(p.extensionName);
  }
  for(const auto& layer_name : enabled_layers) {
    uint32_t count = 0;
    vkEnumerateInstanceExtensionProperties(layer_name.c_str(), &count, nullptr);
    std::vector<VkExtensionProperties> props(count);
    vkEnumerateInstanceExtensionProperties(layer_name.c_str(), &count, props.data());
    for(const auto& p : props) available_extensions.insert(p.extensionName);
  }

  std::vector<const char *> extensions;
  for (auto const& ext : m_b.m_extensions) {
    if (available_extensions.count(ext)) {
      extensions.push_back(ext.c_str());
      VKE_LOG_TRACE("extension ", ext);
    } else {
      VKE_LOG_INFO("extension not available: ", ext);
    }
  }
  std::vector<const char *> layers;
  for (auto const& layer : enabled_layers) {
    layers.push_back(layer.c_str());
  }

  {
    uint32_t available_ext_count = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &available_ext_count,
      nullptr);
    std::vector<VkExtensionProperties> available_ext(available_ext_count);
    vkEnumerateInstanceExtensionProperties(nullptr, &available_ext_count,
      available_ext.data());
    for (auto const& ext: available_ext) {
      std::cout << "- " << ext.extensionName << std::endl;
    }
  }

  VkInstanceCreateInfo ci = { };
  ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  ci.pNext = nullptr;
  ci.flags = 0;
  #ifdef VKE_TARGET_MACOS
  // MoltenVKをportability enumerationでロードするのに必要
  ci.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
  #endif
  ci.pApplicationInfo = &m_b.m_application_info;
  ci.enabledLayerCount = static_cast<uint32_t>(layers.size());
  ci.ppEnabledLayerNames = layers.data();
  ci.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  ci.ppEnabledExtensionNames = extensions.data();
  const void **ppNext = &ci.pNext;
  std::vector<VkLayerSettingEXT> layer_settings = { };
  std::vector<std::vector<const void *>> layer_settings_values = { };
  VkLayerSettingsCreateInfoEXT ci_layer_settings = { };
  if (!m_b.m_layer_settings.empty()) {
    layer_settings.resize(m_b.m_layer_settings.size());
    layer_settings_values.resize(m_b.m_layer_settings.size());
    for (size_t i = 0; i < m_b.m_layer_settings.size(); ++i) {
      auto& e = m_b.m_layer_settings[i];
      std::vector<const void *>& values = layer_settings_values[i];
      values.resize(e.m_values.size());
      for (size_t j = 0; j < values.size(); ++j) {
        values[j] = e.m_values[j].c_str();
      }
      VkLayerSettingTypeEXT ty = e.m_type;
      uint32_t tsz = 0;
      if (ty != VK_LAYER_SETTING_TYPE_STRING_EXT) {
        switch (ty) {
        case VK_LAYER_SETTING_TYPE_BOOL32_EXT:
        case VK_LAYER_SETTING_TYPE_INT32_EXT:
        case VK_LAYER_SETTING_TYPE_UINT32_EXT:
        case VK_LAYER_SETTING_TYPE_FLOAT32_EXT:
          tsz = 4;
          break;
        case VK_LAYER_SETTING_TYPE_INT64_EXT:
        case VK_LAYER_SETTING_TYPE_UINT64_EXT:
        case VK_LAYER_SETTING_TYPE_FLOAT64_EXT:
          tsz = 8;
          break;
        default:
          break;
        }
        VKE_VERIFY(tsz != 0, "unknown layer setting type", ty);
        for (size_t j = 0; j < values.size(); ++j) {
          VKE_VERIFY(e.m_values[j].size() == tsz,
            "invalid layer setting value", static_cast<int>(j));
        }
      }
      layer_settings[i] = {
        .pLayerName = e.m_layer_name.c_str(),
        .pSettingName = e.m_setting_name.c_str(),
        .type = VK_LAYER_SETTING_TYPE_STRING_EXT,
        .valueCount = 1,
        .pValues = values.data(),
      };
    }
    ci_layer_settings = {
      .sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT,
      .pNext = nullptr,
      .settingCount = static_cast<uint32_t>(layer_settings.size()),
      .pSettings = layer_settings.data(),
    };
    *ppNext = &ci_layer_settings;
    ppNext = &ci_layer_settings.pNext;
  }
  #if defined(DEBUG) && !defined(__APPLE__) && !defined(VKE_TARGET_ANDROID)
  // GPU-Assisted Validationを有効化。MoltenVKでは失敗するので使わない。
  VkValidationFeaturesEXT validation_features = { };
  validation_features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
  validation_features.pNext = nullptr;
  validation_features.enabledValidationFeatureCount = 1;
  VkValidationFeatureEnableEXT enabled[] = {
    VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT
  };
  validation_features.pEnabledValidationFeatures = enabled;
  *ppNext = &validation_features;
  ppNext = &validation_features.pNext;
  #endif
  VkResult e = vkCreateInstance(&ci, nullptr, &m_instance);
  if (e == VK_ERROR_EXTENSION_NOT_PRESENT) {
    VKE_LOG_TRACE("vkCreateInstance: extension not present");
  } else if (e == VK_ERROR_INCOMPATIBLE_DRIVER) {
    VKE_LOG_TRACE("vkCreateInstance: incompatible driver");
  }
  VKE_CHECK_VK(e);

  #ifdef DEBUG
  {
    auto cf = (PFN_vkCreateDebugUtilsMessengerEXT)
      vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT");
    if (cf != nullptr) {
      VkDebugUtilsMessengerCreateInfoEXT debug_ci = { };
      debug_ci.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
      debug_ci.pNext = nullptr;
      debug_ci.flags = 0;
      debug_ci.messageSeverity =
        // VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
      debug_ci.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
      debug_ci.pfnUserCallback = debug_callback;
      debug_ci.pUserData = nullptr;
      cf(m_instance, &debug_ci, nullptr, &m_debug_messenger);
    }
  }
  #endif

  {
    uint32_t layer_count = 0;
    vkEnumerateInstanceLayerProperties(&layer_count, nullptr);
    std::vector<VkLayerProperties> available_layers(layer_count);
    vkEnumerateInstanceLayerProperties(&layer_count, available_layers.data());
    VKE_LOG_TRACE("available layers: ", layer_count);
    for (auto const& layer: available_layers) {
      VKE_LOG_TRACE("  layer ", layer.layerName);
    }
  }

  #ifdef VKE_TARGET_WINDOWS
  {
    // capabilities2が使えるかどうか確認する
    auto fp = (PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR)
    vkGetInstanceProcAddr(m_instance,
      "vkGetPhysicalDeviceSurfaceCapabilities2KHR");
    if (fp) {
        VKE_LOG_INFO("VK_KHR_get_surface_capabilities2 is active.");
    } else {
        VKE_LOG_INFO("VK_KHR_get_surface_capabilities2 is not active");
    }
  }
  #endif
}

vke_instance::~vke_instance()
{
  if (m_instance) {
    #ifdef DEBUG
    if (m_debug_messenger) {
      auto df = (PFN_vkDestroyDebugUtilsMessengerEXT)
        vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT");
      if (df != nullptr) {
        df(m_instance, m_debug_messenger, nullptr);
      }
    }
    #endif
    vkDestroyInstance(m_instance, nullptr);
    m_instance = VK_NULL_HANDLE;
    VKE_LOG_INFO("~vke_instance ");
  }
}
