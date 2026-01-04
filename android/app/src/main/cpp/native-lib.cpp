
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <vector>
#include <stdexcept>

// アプリケーションのメイン関数 (SDL_main)
// Main function of the application (SDL_main)
int SDL_main(int argc, char* argv[]) {
    // SDLを初期化 (ビデオサブシステムを有効化)
    // Initialize SDL (enabling the video subsystem)
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    // Vulkanフラグを付けてSDLウィンドウを作成
    // Create an SDL window with the Vulkan flag
    SDL_Window* window = SDL_CreateWindow(
        "SDL3 Vulkan on Android",
        800,
        600,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // --- Vulkanの初期化 (Vulkan Initialization) ---

    // 1. Vulkanインスタンスの作成 (Create Vulkan Instance)
    unsigned int extensionCount = 0;
    // SDLに必要なVulkan拡張機能を取得
    // Get the Vulkan extensions required by SDL
    char const *const *ext = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    std::vector<const char*> extensionNames(extensionCount);
    for (unsigned int i = 0; i < extensionCount; ++i) {
        extensionNames[i] = ext[i];
    }
#if 0
    if (!SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, nullptr)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Vulkan_GetInstanceExtensions failed: %s", SDL_GetError());
        // ... エラー処理 (Error handling) ...
    }
    std::vector<const char*> extensionNames(extensionCount);
    if (!SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, extensionNames.data())) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Vulkan_GetInstanceExtensions failed: %s", SDL_GetError());
        // ... エラー処理 (Error handling) ...
    }
#endif

    VkInstance instance;
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "SDL3 Vulkan App";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "No Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensionNames.size());
    createInfo.ppEnabledExtensionNames = extensionNames.data();
    // (検証レイヤーなどもここで有効化)
    // (Validation layers can be enabled here as well)

    if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
         SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to create Vulkan instance!");
         // ... エラー処理 (Error handling) ...
    }

    // 2. Vulkanサーフェスの作成 (Create Vulkan Surface)
    VkSurfaceKHR surface;
    if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Vulkan_CreateSurface failed: %s", SDL_GetError());
        // ... エラー処理 (Error handling) ...
    }

    // --- この後、物理デバイス選択、論理デバイス作成、スワップチェーン、パイプライン等の設定が続く ---
    // --- After this, continue with physical device selection, logical device creation, swap chain, pipeline setup, etc. ---


    // メインループ
    // Main loop
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }
        // ... レンダリング処理 (Rendering process) ...
    }

    // クリーンアップ
    // Cleanup
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}

#if 0
#include <jni.h>
#include <string>

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_vulkantest_MainActivity_stringFromJNI(
        JNIEnv* env,
        jobject /* this */) {
    std::string hello = "Hello from C++";
    return env->NewStringUTF(hello.c_str());
}
#endif

