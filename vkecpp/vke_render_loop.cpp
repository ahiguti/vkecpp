#include <vkecpp/vke_render_loop.hpp>

void
vke_render_loop::per_frame_data::reset_per_frame()
{
  VKE_ASSERT(!m_waiting_fence);
  // フレームの描画がGPU上で完了したときに、安全に解放できるようになった
  // オブジェクトをここで解放する。m_fence_render_finishedを待ってから
  // この関数を呼ぶこと。
  if (m_command_savelist_transfer != nullptr) {
    m_command_savelist_transfer->clear();
  }
  if (m_command_savelist_graphics != nullptr) {
    m_command_savelist_graphics->clear();
  }
  if (m_command_savelist_transfer != m_command_savelist_graphics) {
    m_si_transfer.clear();
  }
  m_si_graphics.clear();
  m_present_info.clear();
  if (m_command_savelist_transfer != m_command_savelist_graphics) {
    vke_reset_command_buffer(m_command_buffer_transfer, 0);
  }
  vke_reset_command_buffer(m_command_buffer_graphics, 0);
}

vke_render_loop::vke_render_loop(vke_instance_ptr const& dep_instance,
  vke_surface_ptr const& surface, builder const& b0)
  : dep_instance(dep_instance),
    dep_surface(surface),
    m_b(b0),
    m_renderings(m_b.m_renderings),
    m_device(std::make_shared<vke_device>(
      dep_instance, dep_surface, m_b.b_device)),
    m_allocator(std::make_shared<vke_allocator>(m_device)),
    m_swapchain(std::make_shared<vke_swapchain>(m_device, dep_surface,
      *m_b.b_swapchain)),
    m_swapchain_image_views(vke_swapchain_get_image_views(m_swapchain)),
    m_swapchain_depth_format(m_b.m_swapchain_depth_format)
{
  m_fullscreen = m_b.b_swapchain->m_fullscreen;
  VKE_LOG_INFO("vke_render_loop: max in-flight frame count ",
    m_b.m_max_frames_in_flight);
  VKE_LOG_INFO("vke_render_loop: swapchain image count ",
    m_swapchain->get_images().size());

  uint32_t const api_version = m_device->get_phy_properties().apiVersion;
  if (!m_device->is_dynamic_rendering_enabled()) {
    VKE_LOG_INFO("Dynamic rendering not available, falling back to RenderPass");
    m_b.m_use_render_pass = true;
  } else if (api_version < VK_MAKE_VERSION(1, 3, 0)) {
    VKE_LOG_INFO("Vulkan version < 1.3 (",
      VK_VERSION_MAJOR(api_version), ".", VK_VERSION_MINOR(api_version),
      "), forcing RenderPass fallback despite dynamic rendering support");
    m_b.m_use_render_pass = true;
  } else {
    VKE_LOG_INFO("Dynamic rendering enabled");
  }

  init_per_frame();
  init_per_sci();
  reinit_renderer();
  acquire_exclusive_fullscreen_if();
  #if 0
  m_last_ticks = SDL_GetTicks();
  #endif
  m_last_time = std::chrono::high_resolution_clock::now();
}

vke_render_loop::~vke_render_loop()
{
  VKE_LOG_DEBUG("~vke_render_loop");
  wait_idle();
  release_exclusive_fullscreen_if();
}

void
vke_render_loop::reinit_swapchain()
{
  #if 0
  // verification確認用
  vkDestroyBuffer(m_device->get(), (VkBuffer)12345, nullptr);
  #endif
  VKE_LOG_INFO("reinit_swapchain begin");
  wait_idle();
  // std::this_thread::sleep_for(std::chrono::milliseconds(500));
  release_exclusive_fullscreen_if();
  for (auto& pfrd: m_per_frame_data) {
    pfrd.reset_per_frame();
  }
  if (!m_use_old_swapchain) {
    // スワップチェーン再作成の際にoldSwapchainを指定したほう望ましいが、
    // 指定すると、スワップチェーンイメージが再利用された場合にvalidation
    // layerがそれを無効なイメージであると誤検出する。Nsight Graphicsを
    // 使うとそのようなことが起きる。これを回避するためにoldSwapchainは
    // 指定しない。
    m_swapchain_image_views.clear();
    m_swapchain_depth_image_view.reset();
    m_swapchain = nullptr;
  }
  VkExtent2D extent = { };
  {
    VkSurfaceCapabilitiesKHR capa = { };
    VKE_CHECK_VK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
      m_device->get_phy(), dep_surface->get(), &capa));
    extent = capa.currentExtent;
  }
  VKE_LOG_INFO("reinit sc extent ", extent.width, " ", extent.height);
  if (extent.width < 64 || extent.height < 64) {
    // 小さいとdevice lostが起きることがあるので、ある程度小さいときは
    // 描画しない。どれくらい小さいときにdevice lostが起きるかは不明。
    VKE_LOG_DEBUG("empty extent");
    m_empty_extent = true;
    return;
  }
  m_empty_extent = false;
  m_b.b_swapchain->m_fullscreen = m_fullscreen;
  m_swapchain = std::make_shared<vke_swapchain>(m_device, dep_surface,
    *m_b.b_swapchain, m_swapchain); // 古いswapchainを渡す。
  m_swapchain_image_views = vke_swapchain_get_image_views(m_swapchain);
  VKE_LOG_DEBUG("sw image views count ", m_swapchain_image_views.size());
  if (m_swapchain_depth_format != VK_FORMAT_UNDEFINED) {
    // swapchainにdepthイメージを付ける
    m_swapchain_depth_image_view = make_swapchain_depth_image_view(
      m_swapchain, m_allocator, m_swapchain_depth_format);
  } else {
    // swapchainにdepthイメージを付けない
    m_swapchain_depth_image_view.reset();
  }
  init_per_sci(); /* swapchainイメージ数が変わることがあるので
    初期化しなおす必要がある */
  reinit_renderer();
  acquire_exclusive_fullscreen_if();
  VKE_LOG_INFO("reinit_swapchain end");
}

vke_surface_ptr const&
vke_render_loop::get_surface() const
{
  return dep_surface;
}

void
vke_render_loop::wait_idle()
{
  VKE_LOG_INFO("vke_render_loop::wait_idle");
  for (uint32_t fri = 0; fri < m_per_frame_data.size(); ++fri) {
    wait_frame(fri);
  }
  m_device->wait_idle();
}

bool
vke_render_loop::wait_frame(uint32_t frame_idx)
{
  VKE_ASSERT(frame_idx < m_per_frame_data.size());
  per_frame_data& pfrd = m_per_frame_data[frame_idx];
  if (pfrd.m_waiting_fence) {
    // 一周前のフレームのレンダリング終了を待つ
    VkResult const res = vke_wait_for_fence(pfrd.m_fence_render_finished,
      1000000000);
    if (res == VK_TIMEOUT) {
      return false;
    }
    pfrd.m_waiting_fence = false;
  }
  if (!pfrd.m_timestamps.empty()) {
    VKE_ASSERT(pfrd.m_timestamps.size() >= 2);
    VKE_CHECK_VK(vkGetQueryPoolResults(m_device->get(),
      pfrd.m_query_pool->get(), 0,
      static_cast<uint32_t>(pfrd.m_timestamps.size()),
      pfrd.m_timestamps.size() * sizeof(uint64_t),
      pfrd.m_timestamps.data(), sizeof(uint64_t), VK_QUERY_RESULT_64_BIT));
  }
  return true;
}

bool
vke_render_loop::draw()
{
  if (m_minimized || m_empty_extent) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return true;
  }
  if (!wait_frame(m_drawing_frame)) {
    return false;
  }
  per_frame_data& pfrd = get_drawing_frame_data();
  uint32_t swapchain_image_index = 0;
  {
    // 一周前のフレームの描画処理が参照しているリソースを解放し、fenceと
    // command bufferをリセットする。
    pfrd.reset_per_frame();
    // 使用するimageとbufferの状態をリセットする。
    for (auto& rendering: m_renderings) {
      for (auto& rndr: rendering.m_renderers) {
        rndr->top_of_commands(m_drawing_frame, true);
      }
    }
    // swapchainから描画対象image取得を要求する
    VkResult res = vke_acquire_next_image(m_swapchain, 1000000000,
      pfrd.m_sem_sc_image_available, nullptr, swapchain_image_index);
    if (res == VK_ERROR_OUT_OF_DATE_KHR /* || res == VK_SUBOPTIMAL_KHR */ ||
      res == VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT) {
      VKE_LOG_DEBUG("vke_render_loop::draw vkAcquireNextImageKHR", res,
        "reinit swapchain");
      reinit_swapchain();
      return false;
    }
    if (res == VK_ERROR_SURFACE_LOST_KHR) {
      /* androidでアプリがbackgroundになると起きる */
      VKE_LOG_INFO("surface lost");
      m_minimized = true;
      return false;
    }
    if (res == VK_SUBOPTIMAL_KHR) {
      // VKE_LOG_DEBUG("suboptimal");
    } else if (res != VK_SUCCESS) {
      VKE_LOG_ERROR("vke_render_loop::draw vkAcquireNextImageKHR", res);
      return false;
    }
  }
  if (m_b.m_enable_timestamp) {
    if (pfrd.m_query_pool == nullptr) {
      vke_query_pool::builder b = {
        .ci = {
          .queryType = VK_QUERY_TYPE_TIMESTAMP,
          .queryCount = 2,
        },
      };
      pfrd.m_query_pool = std::make_shared<vke_query_pool>(
        m_device, b);
    }
    pfrd.m_timestamps.resize(2);
    pfrd.m_command_savelist_graphics->add(
      std::make_unique<vke_cmd_reset_query_pool>(
        pfrd.m_query_pool, 0, 2));
    // 描画開始timestampを記録する
    pfrd.m_command_savelist_graphics->add(
      std::make_unique<vke_cmd_write_timestamp>(
        pfrd.m_query_pool, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0));
  }
  {
    // 描画に必要なデータをCPUからGPUにコピーするなどの処理。すべての
    // レンダリングの前に呼ぶ。
    for (auto const& rendering: m_renderings) {
      for (auto const& rndr: rendering.m_renderers) {
        rndr->transfer_data(m_drawing_frame,
          *pfrd.m_command_savelist_transfer);
      }
    }
  }
  if (m_use_transfer_queue) {
    // transfer用コマンドバッファにコマンド詰込み
    vke_begin_command_buffer(pfrd.m_command_buffer_transfer,
      VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    for (auto const& cmd : pfrd.m_command_savelist_transfer->m_cmds) {
      (*cmd)(pfrd.m_command_buffer_transfer);
    }
    vke_end_command_buffer(pfrd.m_command_buffer_transfer);
    // 転送コマンドバッファの内容を転送queueに投げる
    auto& si = pfrd.m_si_transfer;
    si.clear();
    si.m_command_buffers.push_back(pfrd.m_command_buffer_transfer);
    // セマフォを待つ必要はない
    si.m_wait_semaphores.clear();
    // 転送が終わったらm_sem_transfer_finishedをsignalする
    si.m_signal_semaphores.push_back(pfrd.m_sem_transfer_finished);
    bool const to_transfer_queue = true; // transfer queueへ投げる。
    VkResult const res = vke_queue_submit(m_device, si, nullptr,
      to_transfer_queue);
    if (res != VK_SUCCESS) {
      VKE_LOG_ERROR("vke_queue_submit(transfer)", res);
      return false;
    }
    // submitしたのでimageとbufferの状態をリセットする。top_of_frameはfalse。
    for (auto const& rndr: m_renderings) {
      for (auto const& r: rndr.m_renderers) {
        r->top_of_commands(m_drawing_frame, false);
      }
    }
  }
  // ここからレンダリングを開始。
  for (size_t ridx = 0; ridx < m_renderings.size(); ++ridx) {
    auto& rendering = m_renderings[ridx];
    // compute pipelineはattachment無しのrenderingの中で実行する。
    bool const is_compute = rendering.m_color_attachments.empty() &&
      rendering.m_depth_attachment.m_resource == nullptr;
    bool is_sc = !is_compute; // swapchainイメージへのレンダリングかどうか
    for (auto const& ca: rendering.m_color_attachments) {
      if (ca.m_resource != nullptr) {
        is_sc = false;
        break;
      }
    }
    if (rendering.m_depth_attachment.m_resource != nullptr) {
      is_sc = false;
    }
    VKE_ASSERT(ridx + 1 < m_renderings.size() || is_sc); /* 最後の
      renderingはswapchainイメージへのレンダリングでなければならない。*/
    // アタッチメントのイメージレイアウト遷移
    if (is_sc) {
      // swapchainイメージへのレンダリング開始前にレイアウトを
      // VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMALにする。
      pfrd.m_command_savelist_graphics->add(vke_image_layout_transition(
        m_swapchain_image_views[swapchain_image_index]->dep_image,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
          VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
          VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        pfrd.m_command_savelist_graphics->get_queue_family_index()));
    } else if (!is_compute) {
      for (size_t ai = 0; ai < rendering.m_color_attachments.size(); ++ai) {
        auto const& ca = rendering.m_color_attachments[ai];
        if (ca.m_resource == nullptr) {
          continue;
        }
        // color attachmentが指定されている場合はそのイメージのレイアウトを
        // VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMALにする。
        pfrd.m_command_savelist_graphics->add(vke_image_layout_transition(
          ca.m_resource->get_gpu_image(m_drawing_frame),
          VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
          VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
          VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
          pfrd.m_command_savelist_graphics->get_queue_family_index()));
      }
      if (rendering.m_depth_attachment.m_resource != nullptr) {
        // depth attachmentが指定されている場合はそのイメージのレイアウトを
        // VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMALにする。
        // stencilは未サポート。
        pfrd.m_command_savelist_graphics->add(vke_image_layout_transition(
          rendering.m_depth_attachment.m_resource->get_gpu_image(
            m_drawing_frame),
          VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
          VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
          VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT |
          VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
          VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
          pfrd.m_command_savelist_graphics->get_queue_family_index()));
      } 
    }
    {
      // renderingの直前の処理。ディスクリプタが参照するイメージの
      // レイアウト遷移とバッファのメモリバリアを入れる。
      for (auto const& rndr: rendering.m_renderers) {
        rndr->rendering_prepare(m_drawing_frame,
          *pfrd.m_command_savelist_graphics);
      }
    }
    if (!is_compute) {
      if (m_b.m_use_render_pass) {
        VKE_ASSERT(ridx < m_rendering_runtime.size());
        auto const& rt = m_rendering_runtime[ridx];
        VKE_ASSERT(rt.m_render_pass != nullptr);
        vke_framebuffer_ptr fb = { };
        if (is_sc) {
          VKE_ASSERT(swapchain_image_index < rt.m_framebuffers_sc.size());
          fb = rt.m_framebuffers_sc[swapchain_image_index];
        } else {
          VKE_ASSERT(m_drawing_frame < rt.m_framebuffers_frame.size());
          fb = rt.m_framebuffers_frame[m_drawing_frame];
        }
        VKE_ASSERT(fb != nullptr);
        VkRect2D render_area = { { 0, 0 }, rt.m_extent };
        std::vector<VkClearValue> clear_values;
        size_t const color_count = is_sc ? 1 : rendering.m_color_attachments.size();
        clear_values.reserve(color_count + (rt.m_has_depth ? 1 : 0));
        for (size_t ai = 0; ai < color_count; ++ai) {
          VkClearValue cv = { };
          cv.color = { .float32 = { 0.0f, 0.0f, 0.0f, 1.0f } };
          if (!is_sc) {
            auto const& ca = rendering.m_color_attachments[ai];
            if (ca.m_attachment_info != nullptr) {
              cv = ca.m_attachment_info->clearValue;
            }
          }
          clear_values.push_back(cv);
        }
        if (rt.m_has_depth) {
          VkClearValue cv = { };
          cv.depthStencil = { 1.0f, 0 };
          if (!is_sc && rendering.m_depth_attachment.m_attachment_info != nullptr) {
            cv = rendering.m_depth_attachment.m_attachment_info->clearValue;
          }
          clear_values.push_back(cv);
        }
        pfrd.m_command_savelist_graphics->add(
          std::make_unique<vke_cmd_begin_render_pass>(
            rt.m_render_pass->get(), fb->get(), render_area,
            std::move(clear_values)));
      } else {
        // rendering_infoを作りrenderingを開始。
        vke_rendering_info ri = { };
        if (is_sc) {
          // swapchainイメージへのレンダリング
          ri.set_color_depth(
            &m_swapchain_image_views[swapchain_image_index], 1,
            m_swapchain_depth_image_view);
        } else {
          // 指定されたcolorとdepthへのレンダリング
          std::vector<vke_image_view_ptr> color_views(
            rendering.m_color_attachments.size());;
          for (size_t ai = 0; ai < rendering.m_color_attachments.size(); ++ai) {
            auto const& ca = rendering.m_color_attachments[ai];
            VKE_ASSERT(ca.m_resource != nullptr);
            color_views[ai] = ca.m_resource->get_gpu_image_view(
              m_drawing_frame);
          }
          auto const& depth_res = rendering.m_depth_attachment.m_resource;
          vke_image_view_ptr depth_view = depth_res != nullptr ?
            depth_res->get_gpu_image_view(m_drawing_frame) : nullptr;
          ri.set_color_depth(color_views.data(), color_views.size(), depth_view);
        }
        // renderingにattachment_infoが指定されている場合は反映させる。
        for (size_t ai = 0; ai < rendering.m_color_attachments.size(); ++ai) {
          auto& ca = rendering.m_color_attachments[ai];
          if (ca.m_attachment_info == nullptr ||
            ai >= ri.m_color_attachments.size()) {
            continue;
          }
          auto const& src = *ca.m_attachment_info;
          auto& dst = ri.m_color_attachments[ai].m_attachment_info;
          dst.clearValue = src.clearValue;
          dst.loadOp = src.loadOp;
          dst.storeOp = src.storeOp;
        }
        if (rendering.m_depth_attachment.m_attachment_info != nullptr) {
          auto const& src = *rendering.m_depth_attachment.m_attachment_info;
          auto& dst = ri.m_depth_attachment.m_attachment_info;
          dst.clearValue = src.clearValue;
          dst.loadOp = src.loadOp;
          dst.storeOp = src.storeOp;
        }
        pfrd.m_command_savelist_graphics->add(
          std::make_unique<vke_cmd_begin_rendering>(m_device, ri));
      }
    }
    for (auto const& rndr: rendering.m_renderers) {
      rndr->rendering_draw(m_drawing_frame,
        *pfrd.m_command_savelist_graphics);
    }
    if (!is_compute) {
      // レンダリングを終了
      if (m_b.m_use_render_pass) {
        pfrd.m_command_savelist_graphics->add(
          std::make_unique<vke_cmd_end_render_pass>());
      } else {
        pfrd.m_command_savelist_graphics->add(
          std::make_unique<vke_cmd_end_rendering>(m_device));
      }
    }
    if (is_sc) {
      auto const scimg =
        m_swapchain_image_views[swapchain_image_index]->dep_image;
      // レンダリング終了後のswapchainイメージのレイアウトを
      // VK_IMAGE_LAYOUT_PRESENT_SRC_KHRにする。
      pfrd.m_command_savelist_graphics->add(vke_image_layout_transition(
        scimg, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0,
        pfrd.m_command_savelist_graphics->get_queue_family_index()));
      // 次にswapchainイメージを参照するのはvkQueuePresentKHRと
      // vkAcquireNextImageKHRを経た後なので、VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
      // 状態にしておく。
      scimg->set_cur_state(
        vke_image_i::state{ VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
          VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0 });
    }
  }
  if (m_b.m_enable_timestamp) {
    // 描画終了timestampを記録する
    pfrd.m_command_savelist_graphics->add(
      std::make_unique<vke_cmd_write_timestamp>(
        pfrd.m_query_pool, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 1));
  }
  {
    // 描画用コマンドバッファにコマンド詰込み
    vke_begin_command_buffer(pfrd.m_command_buffer_graphics,
      VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    for (auto const& cmd : pfrd.m_command_savelist_graphics->m_cmds) {
      (*cmd)(pfrd.m_command_buffer_graphics);
    }
    vke_end_command_buffer(pfrd.m_command_buffer_graphics);
  }
  {
    // コマンドバッファの内容をqueueに投げる
    auto& si = pfrd.m_si_graphics;
    si.clear();
    si.m_command_buffers.push_back(pfrd.m_command_buffer_graphics);
    if (m_use_transfer_queue) {
      si.m_wait_semaphores.push_back({
        pfrd.m_sem_transfer_finished, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT });
    }
    si.m_wait_semaphores.push_back({
      pfrd.m_sem_sc_image_available,
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT });
    si.m_signal_semaphores.push_back(
      m_per_sci_data[swapchain_image_index].m_sem_render_finished);
    pfrd.m_waiting_fence = true;
    vke_reset_fence(pfrd.m_fence_render_finished);
    bool const to_transfer_queue = false; // graphics queueへ投げる。
    VkResult const res = vke_queue_submit(m_device, si,
      pfrd.m_fence_render_finished, to_transfer_queue);
    if (res != VK_SUCCESS) {
      pfrd.m_waiting_fence = false; // fenceはsignalされないので待たない。
      VKE_LOG_ERROR("vke_queue_submit(graphics)", res);
      return false;
    }
  }
  {
    // ウインドウに表示
    auto& pi = pfrd.m_present_info;
    pi.clear();
    // VKE_LOG_INFO("vke_render_loop::draw sci=", swapchain_image_index);
    pi.m_swapchains.push_back({ m_swapchain, swapchain_image_index });
    pi.m_wait_semaphores.push_back({
      m_per_sci_data[swapchain_image_index].m_sem_render_finished });
    VkResult res = vke_queue_present(m_device, pi);
    if (res == VK_ERROR_OUT_OF_DATE_KHR /* || res == VK_SUBOPTIMAL_KHR */ ||
      res == VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT) {
      VKE_LOG_DEBUG("vke_render_loop::draw vkQueuePresentKHR", res,
        "reinit swapchain");
      reinit_swapchain();
      return false;
    }
    if (res == VK_ERROR_SURFACE_LOST_KHR) {
      /* androidでアプリがbackgroundになると起きる */
      VKE_LOG_INFO("surface lost");
      m_minimized = true;
      return false;
    }
    if (res == VK_SUBOPTIMAL_KHR) {
      // VKE_LOG_DEBUG("suboptimal");
    } else {
      VKE_CHECK_VK(res);
    }
  }
  {
    // 描画対象フレームを進める
    if (++m_drawing_frame >= m_per_frame_data.size()) {
      m_drawing_frame = 0;
    }
    // VKE_LOG_INFO("frame", m_drawing_frame);
    ++m_frame_count;
    #if 0
    static uint32_t constexpr frame_div = 256;
    if (m_frame_count % frame_div == 0) {
      uint64_t t = SDL_GetTicks();
      if (t - m_last_ticks >= 1000) {
        double fps = (m_frame_count - m_last_frame_count) * 1000.0
          / static_cast<double>(t - m_last_ticks);
        VKE_LOG_DEBUG(fps, " fps");
        m_last_frame_count = m_frame_count;
        m_last_ticks = t;
      }
    }
    #endif
  }
  // 一周前の描画が終わるまで待つ
  bool const r = wait_frame(m_drawing_frame);
  {
    auto cur_time = std::chrono::high_resolution_clock::now();
    auto const elapsed = cur_time - m_last_time;
    m_frame_cpu_time_ns =
      std::chrono::duration<double, std::nano>(elapsed).count();
    m_last_time = cur_time;
  }
  return r;
}

void
vke_render_loop::set_fullscreen(bool v)
{
  m_fullscreen = v;
  if (!m_fullscreen) {
    release_exclusive_fullscreen_if();
  }
  reinit_swapchain();
}

bool
vke_render_loop::get_fullscreen() const
{
  return m_fullscreen;
}

void
vke_render_loop::set_minimized(bool v)
{
  m_minimized = v;
  // device lostを防ぐために、この関数が返る前に必ずidleになるようにする。
  wait_idle();
}

bool
vke_render_loop::get_minimized() const
{
  return m_minimized;
}

bool
vke_render_loop::get_empty_extent() const
{
  return m_empty_extent;
}

void
vke_render_loop::resized()
{
  reinit_swapchain();
}

vke_render_loop::per_frame_data&
vke_render_loop::get_drawing_frame_data()
{
  return m_per_frame_data[m_drawing_frame];
}

uint32_t
vke_render_loop::get_drawing_frame_index() const
{
  return m_drawing_frame;
}

uint32_t
vke_render_loop::get_num_in_flight_frames() const
{
  return static_cast<uint32_t>(m_per_frame_data.size());
}

double
vke_render_loop::get_frame_gpu_time_ns() const
{
  auto const& timestamps = m_per_frame_data[m_drawing_frame].m_timestamps;
  if (timestamps.size() < 2) {
    return 0.0;
  }
  uint64_t const t0 = timestamps[0];
  uint64_t const t1 = timestamps[1];
  double const period = m_device->get_phy_properties().limits.timestampPeriod;
  return (t1 - t0) * period;
}

double
vke_render_loop::get_frame_cpu_time_ns() const
{
  return m_frame_cpu_time_ns;
}

void
vke_render_loop::init_per_frame()
{
  m_per_frame_data.clear();
  m_per_frame_data.resize(m_b.m_max_frames_in_flight);
  // in-flightフレーム毎に保持するデータを初期化
  for (size_t fri = 0; fri < m_per_frame_data.size(); ++fri) {
    auto &pfrd = m_per_frame_data[fri];
    // コマンドプールとコマンドバッファを作成
    {
      vke_command_pool::builder b = {};
      #if 0
      b.ci.queueFamilyIndex = m_device->get_vkb_device().get_queue_index(
        vkb::QueueType::transfer).value();
      #endif
      #if 1
      b.ci.queueFamilyIndex = m_device->get_graphics_queue().m_family_index;
      /* 現状では転送専用queueは使わないので、転送コマンドもgraphics queue
        へ投げる。vke_queue_submitの呼び出し箇所も参照。*/
      #endif
      pfrd.m_command_pool_transfer = std::make_shared<vke_command_pool>(
        m_device, std::move(b));
    }
    {
      vke_command_pool::builder b = {
        .ci = {
          .queueFamilyIndex = m_device->get_graphics_queue().m_family_index,
        },
      };
      pfrd.m_command_pool_graphics = std::make_shared<vke_command_pool>(
        m_device, std::move(b));
    }
    pfrd.m_command_buffer_transfer = std::make_shared<vke_command_buffer>(
      pfrd.m_command_pool_transfer, vke_command_buffer::builder());
    pfrd.m_command_buffer_graphics = std::make_shared<vke_command_buffer>(
      pfrd.m_command_pool_graphics, vke_command_buffer::builder());
    // 描画完了をホストに知らせるのに使うfenceを作成
    pfrd.m_fence_render_finished = std::make_shared<vke_fence>(
      m_device, false);
    pfrd.m_waiting_fence = false;
    // 描画開始可能、転送完了、描画完了を知らせるのに使うsemaphoreを作成
    pfrd.m_sem_sc_image_available =
      std::make_shared<vke_semaphore>(m_device);
    pfrd.m_sem_transfer_finished =
      std::make_shared<vke_semaphore>(m_device);
    if (pfrd.m_command_savelist_graphics == nullptr) {
      pfrd.m_command_savelist_graphics =
        std::make_shared<vke_command_savelist>();
    }
    pfrd.m_command_savelist_graphics->set_queue_family_index(
      m_device->get_graphics_queue().m_family_index);
    if (m_use_transfer_queue) {
      if (pfrd.m_command_savelist_transfer == nullptr) {
        pfrd.m_command_savelist_transfer =
          std::make_shared<vke_command_savelist>();
      }
      pfrd.m_command_savelist_transfer->set_queue_family_index(
        m_device->get_transfer_queue().m_family_index);
    } else {
      pfrd.m_command_savelist_transfer = pfrd.m_command_savelist_graphics;
    }
  }
}

void
vke_render_loop::init_per_sci()
{
  // スワップチェーンイメージ毎に保持するデータを初期化
  m_per_sci_data.resize(m_swapchain->get_images().size());
  for (size_t sci = 0; sci < m_per_sci_data.size(); ++sci) {
    auto& psci = m_per_sci_data[sci];
    // queueのsubmitでsignalされ、presentでwaitされるsemaphoreを作成
    psci.m_sem_render_finished =
      std::make_shared<vke_semaphore>(m_device);
  }
}

void
vke_render_loop::reinit_renderer()
{
  VKE_LOG_INFO("reinit_renderer");
  m_descriptor_pool = std::make_shared<vke_descriptor_pool>(m_device,
    m_b.b_descriptor_pool);
  m_compiler = std::make_shared<shaderc::Compiler>();
  VkExtent2D const swapchain_extent = m_swapchain->get_extent();
  if (m_b.m_use_render_pass) {
    m_rendering_runtime.clear();
    m_rendering_runtime.resize(m_renderings.size());
  }
  for (size_t ridx = 0; ridx < m_renderings.size(); ++ridx) {
    auto const& rendering = m_renderings[ridx];
    bool is_sc = true; // swapchain対象かどうか
    VkExtent2D target_extent = { }; // renderingの描画対象imageのサイズ
    vke_pipeline_rendering_create_info prci = { }; /* アタッチメントの
      フォーマットを記録する*/
    bool const is_compute = rendering.m_color_attachments.empty() &&
      rendering.m_depth_attachment.m_resource == nullptr;
    if (m_b.m_use_render_pass) {
      auto& rt = m_rendering_runtime[ridx];
      rt.m_is_compute = is_compute;
    }
    for (auto const& ca: rendering.m_color_attachments) {
      if (ca.m_resource != nullptr) {
        // color attachmentにresourceが指定しているのでそれが描画対象。
        ca.m_resource->set_allocator(m_allocator, m_per_frame_data.size(),
          swapchain_extent);
        prci.m_color_attachment_formats.push_back(
          ca.m_resource->get_field_format()[0]);
        is_sc = false;
        if (target_extent.width == 0) {
          auto const e3d = ca.m_resource->get_gpu_image(0)->get_extent();
          target_extent = { e3d.width, e3d.height };
        }
      }
    }
    auto const& dca = rendering.m_depth_attachment;
    if (dca.m_resource != nullptr) {
      // depth attachmentにresourceが指定しているのでそれが描画対象。
      dca.m_resource->set_allocator(m_allocator, m_per_frame_data.size(),
        swapchain_extent);
      prci.ci.depthAttachmentFormat = dca.m_resource->get_field_format()[0];
      is_sc = false;
    }
    if (is_sc) {
      // swapchainへのレンダリング
      target_extent = swapchain_extent;
      VKE_LOG_INFO("draw sc extent", swapchain_extent.width,
        swapchain_extent.height);
      prci.m_color_attachment_formats.clear();
      prci.m_color_attachment_formats.push_back(m_swapchain->get_format());
      prci.ci.depthAttachmentFormat = m_swapchain_depth_format;
    } else {
      // swapchain以外へのレンダリング
      VKE_LOG_INFO("draw nosc extent", target_extent.width,
        target_extent.height);
    }
    // Vulkan 1.2互換: render pass / framebuffer を作る
    vke_render_pass_ptr new_rp = { };
    std::vector<vke_framebuffer_ptr> new_fb_sc = { };
    std::vector<vke_framebuffer_ptr> new_fb_frame = { };
    bool new_has_depth = false;
    if (m_b.m_use_render_pass && !is_compute) {
      new_has_depth = (prci.ci.depthAttachmentFormat != VK_FORMAT_UNDEFINED);
      vke_render_pass::builder rpb = { };
      {
        // attachment descriptions + references
        uint32_t att_index = 0;
        for (size_t ai = 0; ai < prci.m_color_attachment_formats.size(); ++ai) {
          VkAttachmentDescription ad = { };
          ad.format = prci.m_color_attachment_formats[ai];
          ad.samples = VK_SAMPLE_COUNT_1_BIT;
          VkAttachmentLoadOp load_op = VK_ATTACHMENT_LOAD_OP_CLEAR;
          VkAttachmentStoreOp store_op = VK_ATTACHMENT_STORE_OP_STORE;
          if (!is_sc) {
            auto const& ca = rendering.m_color_attachments[ai];
            if (ca.m_attachment_info != nullptr) {
              load_op = ca.m_attachment_info->loadOp;
              store_op = ca.m_attachment_info->storeOp;
            }
          }
          ad.loadOp = load_op;
          ad.storeOp = store_op;
          ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
          ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          ad.initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
          ad.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
          rpb.m_attachments.push_back(ad);
          rpb.m_color_refs.push_back({ att_index,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });
          ++att_index;
        }
        if (new_has_depth) {
          VkAttachmentDescription ad = { };
          ad.format = prci.ci.depthAttachmentFormat;
          ad.samples = VK_SAMPLE_COUNT_1_BIT;
          VkAttachmentLoadOp load_op = VK_ATTACHMENT_LOAD_OP_CLEAR;
          VkAttachmentStoreOp store_op = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          if (!is_sc && rendering.m_depth_attachment.m_attachment_info != nullptr) {
            load_op = rendering.m_depth_attachment.m_attachment_info->loadOp;
            store_op = rendering.m_depth_attachment.m_attachment_info->storeOp;
          }
          ad.loadOp = load_op;
          ad.storeOp = store_op;
          ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
          ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          ad.initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
          ad.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
          rpb.m_attachments.push_back(ad);
          rpb.m_has_depth = true;
          rpb.m_depth_ref = { att_index,
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
        }
        // A minimal dependency for attachment output
        rpb.m_dependency = {
          .srcSubpass = VK_SUBPASS_EXTERNAL,
          .dstSubpass = 0,
          .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
          .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
          .srcAccessMask = 0,
          .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
            VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        };
      }
      new_rp = std::make_shared<vke_render_pass>(m_device, rpb);

      // framebuffers
      if (is_sc) {
        new_fb_sc.resize(m_swapchain_image_views.size());
        for (size_t sci = 0; sci < m_swapchain_image_views.size(); ++sci) {
          vke_framebuffer::builder fbb = { };
          fbb.m_render_pass = new_rp;
          fbb.m_extent = target_extent;
          fbb.m_attachments.push_back(m_swapchain_image_views[sci]->get());
          if (new_has_depth && m_swapchain_depth_image_view != nullptr) {
            fbb.m_attachments.push_back(m_swapchain_depth_image_view->get());
          }
          new_fb_sc[sci] = std::make_shared<vke_framebuffer>(m_device, fbb);
        }
      } else {
        new_fb_frame.resize(m_per_frame_data.size());
        for (size_t fi = 0; fi < m_per_frame_data.size(); ++fi) {
          vke_framebuffer::builder fbb = { };
          fbb.m_render_pass = new_rp;
          fbb.m_extent = target_extent;
          for (auto const& ca: rendering.m_color_attachments) {
            VKE_ASSERT(ca.m_resource != nullptr);
            fbb.m_attachments.push_back(
              ca.m_resource->get_gpu_image_view(fi)->get());
          }
          if (new_has_depth) {
            auto const& depth_res = rendering.m_depth_attachment.m_resource;
            if (depth_res != nullptr) {
              fbb.m_attachments.push_back(
                depth_res->get_gpu_image_view(fi)->get());
            }
          }
          new_fb_frame[fi] = std::make_shared<vke_framebuffer>(m_device, fbb);
        }
      }

      prci.m_render_pass = new_rp;
      prci.m_subpass = 0;
    }
    for (auto const& rndr: rendering.m_renderers) {
      rndr->reinit_renderer(dep_surface, m_device, m_allocator,
        m_descriptor_pool, m_per_frame_data.size(), target_extent,
        swapchain_extent, prci, m_compiler);
    }
    if (m_b.m_use_render_pass) {
      auto& rt = m_rendering_runtime[ridx];
      // rendererのreinitが終わってから差し替える (旧パイプラインが旧render passを参照している可能性があるため)
      rt.m_is_swapchain = is_sc;
      rt.m_has_depth = (!is_compute) ? (prci.ci.depthAttachmentFormat != VK_FORMAT_UNDEFINED) : false;
      rt.m_extent = target_extent;
      rt.m_render_pass = new_rp;
      rt.m_framebuffers_sc = std::move(new_fb_sc);
      rt.m_framebuffers_frame = std::move(new_fb_frame);
    }
  }
}

void
vke_render_loop::release_exclusive_fullscreen_if()
{
  VKE_LOG_DEBUG("release_exclusive_fullscreen_if ", m_fullscreen);
  if (m_exclusive_fullscreen) {
    m_exclusive_fullscreen = false;
    #ifdef VKE_TARGET_WINDOWS
    auto vkReleaseFullscreenExclusiveModeEXT =
      reinterpret_cast<PFN_vkReleaseFullScreenExclusiveModeEXT>(
        vkGetDeviceProcAddr(m_device->get(),
        "vkReleaseFullScreenExclusiveModeEXT"));
    if (vkReleaseFullscreenExclusiveModeEXT) {
      VkResult res = vkReleaseFullscreenExclusiveModeEXT(m_device->get(),
        m_swapchain->get());
      if (res == VK_SUCCESS) {
        VKE_LOG_DEBUG("release exclusive fullscreen");
      } else {
        VKE_LOG_DEBUG("vkReleaseFullscreenExclusiveModeEXT: ", res);
      };
    } else {
      VKE_LOG_DEBUG("vkReleaseFullscreenExclusiveModeEXT not available");
    }
    #endif
  }
}

void
vke_render_loop::acquire_exclusive_fullscreen_if()
{
  VKE_LOG_DEBUG("acquire_exclusive_fullscreen_if ", m_fullscreen);
  if (m_fullscreen && !m_exclusive_fullscreen) {
    m_exclusive_fullscreen = true;
    #ifdef VKE_TARGET_WINDOWS
    auto vkAcquireFullscreenExclusiveModeEXT =
      reinterpret_cast<PFN_vkAcquireFullScreenExclusiveModeEXT>(
        vkGetDeviceProcAddr(m_device->get(),
        "vkAcquireFullScreenExclusiveModeEXT"));
    if (vkAcquireFullscreenExclusiveModeEXT) {
      VkResult res = vkAcquireFullscreenExclusiveModeEXT(m_device->get(),
        m_swapchain->get());
      if (res == VK_SUCCESS) {
        VKE_LOG_INFO("acquire exclusive fullscreen");
      } else {
        // present modeをmailboxにしていると失敗する(nvidiaの制限であるらしい)
        VKE_LOG_INFO("vkAcquireFullscreenExclusiveModeEXT: ", res);
      }
    } else {
      VKE_LOG_INFO("vkAcquireFullscreenExclusiveModeEXT not available");
    }
    #endif
  }
}
