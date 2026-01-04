#ifndef VKE_RENDER_LOOP_HPP
#define VKE_RENDER_LOOP_HPP

#include <vkecpp/vke_renderer.hpp>
#include <vkecpp/vke_rendering_info.hpp>
#include <vkecpp/vke_query_pool.hpp>
#include <vkecpp/vke_framebuffer.hpp>
#include <vkecpp/vke_swapchain.hpp>
#include <thread>
#include <chrono>

struct vke_render_loop : private noncopyable {
  struct rendering_info {
    struct attachment_info {
      // 描画対象のcolorやdepthなどのイメージ
      vke_resource_ptr m_resource = { };
      // clear値などを指定するときに使う。指定しないときはnullptr。
      std::shared_ptr<VkRenderingAttachmentInfo> m_attachment_info = { };
    };
    // 描画対象のcolorイメージ。スワップチェーンイメージを使う場合は空にする。
    std::vector<attachment_info> m_color_attachments = { };
    // 描画対象のdepthイメージ。スワップチェーンイメージを使う場合はdepth
    // 有効にする場合であっても空にする。
    attachment_info m_depth_attachment = { };
    // 描画パイプライン
    std::vector<vke_renderer_ptr> m_renderers = { };
  };
  struct builder {
    // device作成の設定。
    vke_device::builder b_device = { };
    // swapchain作成の設定。
    std::shared_ptr<vke_swapchain::builder> b_swapchain
      = std::make_shared<vke_swapchain::builder>();
    // swapchainのdepthイメージのフォーマット。UNDEFINEDのときは
    // swapchainにdepthを付けない。
    VkFormat m_swapchain_depth_format = VK_FORMAT_D32_SFLOAT;
    // 動的レンダリングのパイプラインなど
    std::vector<vke_render_loop::rendering_info> m_renderings = { };
    // 転送と描画処理のバッファリング数
    uint32_t m_max_frames_in_flight = 2;
    // 転送キューを使うかどうか。falseのときはgraphicsキューで転送する。
    // graphicsとtransferのfamilyが異なるケースは未テスト。
    // 大抵これはfalseのほうが速いはず。
    bool m_use_transfer_queue = false;
    // ディスクリプタプールの設定
    vke_descriptor_pool::builder b_descriptor_pool = {
      .m_max_sets = 100,
      .m_sizes = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 100 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 100 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 100 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 100 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 100 },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100 }
      }
    };
    bool m_enable_timestamp = true;
    // Vulkan 1.3環境でもRenderPassを使うかどうか
    bool m_use_render_pass = false;
  };
  vke_render_loop(vke_instance_ptr const& instance,
    vke_surface_ptr const& surface, builder const& b);
  ~vke_render_loop();
  vke_surface_ptr const& get_surface() const;
  void set_fullscreen(bool v);
  bool get_fullscreen() const;
  void set_minimized(bool v);
  bool get_minimized() const;
  uint32_t get_drawing_frame_index() const;
  uint32_t get_num_in_flight_frames() const;
  double get_frame_gpu_time_ns() const;
    // timestamp有効のとき、現在描画中のフレームの前回描画にかかった
    // GPU時間を返す。
  double get_frame_cpu_time_ns() const;
  void resized();
  bool draw();
  void wait_idle();
private:
  struct rendering_runtime {
    bool m_is_compute = false;
    bool m_is_swapchain = false;
    bool m_has_depth = false;
    VkExtent2D m_extent = { };
    vke_render_pass_ptr m_render_pass = { };
    std::vector<vke_framebuffer_ptr> m_framebuffers_sc = { };
    std::vector<vke_framebuffer_ptr> m_framebuffers_frame = { };
  };
  struct per_frame_data {
    /* swapchainの描画imageが利用可能になったときsignalされるsemaphore */
    vke_semaphore_ptr m_sem_sc_image_available = { };
    /* transfer queueの内容を実行しおわったときにsignalされるsemaphore */
    vke_semaphore_ptr m_sem_transfer_finished = { };
    /* command bufferの内容を実行しおわったときに通知されるfence */
    vke_fence_ptr m_fence_render_finished = { };
    /* 転送コマンドのリスト。GPU上で実行が完了するまで保持する。*/
    std::shared_ptr<vke_command_savelist> m_command_savelist_transfer = { };
    /* 描画コマンドのリスト。GPU上で実行が完了するまで保持する。*/
    std::shared_ptr<vke_command_savelist> m_command_savelist_graphics = { };
    /* transfer用command bufferを割り当てる元の プール */
    vke_command_pool_ptr m_command_pool_transfer = { };
    /* graphics用command bufferを割り当てる元の プール */
    vke_command_pool_ptr m_command_pool_graphics = { };
    /* 転送キューへ投げるコマンド列を保持する */
    vke_command_buffer_ptr m_command_buffer_transfer = { };
    /* グラフィックスキューへ投げるコマンド列を保持する */
    vke_command_buffer_ptr m_command_buffer_graphics = { };
    /* timestampを記録する場合に使う */
    vke_query_pool_ptr m_query_pool = { };
    std::vector<uint64_t> m_timestamps = { };
    vke_submit_info m_si_transfer = { };
    vke_submit_info m_si_graphics = { };
    vke_present_info m_present_info = { };
    /* trueならfenceを待つ必要がある。*/
    bool m_waiting_fence = false;
    void reset_per_frame();
  };
  /* スワップチェーンイメージ数だけ用意するデータ。swapchain_image_indexでイン
   * デックスすること。*/
  struct per_sci_data {
    // vkQueueSubmitからvkQueuePresentKHRへ通知されるsemaphoreはimage_index
    // でindexする。vkAcquireNextImageKHRは同じimage_indexを連続して返すことが
    // あり、そのときframe_indexでindexしたsemaphoreをアクセスすると使用中
    // となるのことがあるので、そうならないようにimage_indexでindexするべき。
    // https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html
    vke_semaphore_ptr m_sem_render_finished = { }; /*
      queue submitでsignalされ、queue presentで待つsemaphore */
  };
  void reinit_renderer();
  void init_per_frame();
  void init_per_sci();
  void reinit_swapchain();
  bool get_empty_extent() const;
  void acquire_exclusive_fullscreen_if();
  void release_exclusive_fullscreen_if();
  per_frame_data& get_drawing_frame_data();
  bool wait_frame(uint32_t frame_idx);
private:
  vke_instance_ptr const dep_instance = { };
  vke_surface_ptr const dep_surface = { };
  builder m_b = { };
  bool const m_use_transfer_queue = { };
  std::vector<rendering_info> m_renderings = { };
  vke_device_ptr m_device = { };
  vke_allocator_ptr m_allocator = { };
  vke_swapchain_ptr m_swapchain = { };
  std::vector<vke_image_view_ptr> m_swapchain_image_views = { };
  VkFormat m_swapchain_depth_format = VK_FORMAT_D32_SFLOAT;
  vke_image_view_ptr m_swapchain_depth_image_view = { };
  std::vector<per_frame_data> m_per_frame_data = { }; // in-flightの数だけ
  std::vector<per_sci_data> m_per_sci_data = { }; // スワップチェーンの数だけ
  vke_descriptor_pool_ptr m_descriptor_pool = { };
  vke_compiler_ptr m_compiler = { };
  uint32_t m_drawing_frame = 0; // 現在描画中フレーム。m_per_frame_dataのindex
  uint32_t m_frame_count = 0; // 累計描画フレーム数
  uint64_t m_last_ticks = 0; // fps計算用
  uint64_t m_last_frame_count = 0; // fps計算用
  std::chrono::high_resolution_clock::time_point m_last_time = { };
  double m_frame_cpu_time_ns = 0.0;
  bool m_minimized = false; // 最小化されている
  bool m_empty_extent = false; // ウインドウのサイズが小さすぎる
  bool m_fullscreen = false; // ウインドウがフルスクリーンモード
  bool m_exclusive_fullscreen = false; // Vulkanの排他フルスクリーンモード
  bool m_use_old_swapchain = false; // 再作成の際にoldSwapchainを使う
  std::vector<rendering_runtime> m_rendering_runtime = { };
};
typedef std::shared_ptr<vke_render_loop> vke_render_loop_ptr;

#endif
