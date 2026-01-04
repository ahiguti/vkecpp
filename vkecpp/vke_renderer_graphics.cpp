#include "vke_renderer_graphics.hpp"

vke_renderer_graphics::vke_renderer_graphics(std::string const& name,
  builder const& b)
  : vke_renderer_base(name), m_b(b)
{
  // m_vertex_instanceにはオブジェクトの数だけ頂点データとインスタンスデータが
  // 入っているが、それらのフォーマットは一致していなければならないので、ここで
  // 確認する。頂点属性のlocationは、頂点データ、インスタンスデータの順にその
  // フォーマットから連番で割り当てられ、シェーダのlayout(location=?)の値はそ
  // れに対応していなければならない。
  for (size_t oi = 1; oi < m_b.m_vertex_instance.size(); ++oi) {
    auto const& vi0 = m_b.m_vertex_instance[0];
    auto const& vi = m_b.m_vertex_instance[oi];
    VKE_ASSERT(vi0.m_vertex->get_record_size() ==
      vi.m_vertex->get_record_size());
    VKE_ASSERT(vi0.m_vertex->get_field_format() ==
      vi.m_vertex->get_field_format());
    VKE_ASSERT(vi0.m_instance->get_record_size() ==
      vi.m_instance->get_record_size());
    VKE_ASSERT(vi0.m_instance->get_field_format() ==
      vi.m_instance->get_field_format());
  }
}

void
vke_renderer_graphics::reinit_renderer(vke_surface_ptr const& surface,
  vke_device_ptr& device, vke_allocator_ptr& allocator,
  vke_descriptor_pool_ptr& descriptor_pool,
  size_t frames_num, VkExtent2D const& target_extent,
  VkExtent2D const& swapchain_extent,
  vke_pipeline_rendering_create_info const& rendering_ci,
  vke_compiler_ptr const& compiler)
{
  VKE_LOG_DEBUG("vke_renderer_graphics::reinit_renderer ", m_name);
  vke_renderer_base::reinit_renderer(
    surface, device, allocator, descriptor_pool, frames_num, target_extent,
    swapchain_extent, rendering_ci, compiler);
  {
    // descriptorのバインディングに使用するリソースについては基底クラスで
    // アロケータがセットされている。ここでは頂点データとインスタンスデータ
    // のアロケータをセットする。
    for (auto& vi: m_b.m_vertex_instance) {
      // 頂点とインスタンスについては、描画フレームごとにバッファを作る
      if (vi.m_index != nullptr) {
        vi.m_index->set_allocator(dep_allocator, frames_num, swapchain_extent);
      }
      vi.m_vertex->set_allocator(dep_allocator, frames_num, swapchain_extent);
      if (vi.m_instance != nullptr) {
        vi.m_instance->set_allocator(dep_allocator, frames_num,
          swapchain_extent);
      }
    }
  }
  // graphics pipelineを作る
  {
    vke_pipeline_graphics::builder& gpb = m_b.b_pipeline_graphics;
    {
      VKE_LOG_INFO("renderer_graphics viewport", target_extent.width,
        target_extent.height);
      gpb.m_viewport.width = static_cast<float>(target_extent.width);
      gpb.m_viewport.height = static_cast<float>(target_extent.height);
      gpb.m_scissor.extent.width = target_extent.width;
      gpb.m_scissor.extent.height = target_extent.height;
    }
    // 頂点入力のbinding=0は頂点データ、binding=1はインスタンスデータに
    // 使用する。
    // locationは頂点データ、インスタンスデータの順に連番で割り当てる。
    //   layout (location = 0) in vec3 vin_position; // 頂点データ
    //   layout (location = 1) in vec3 vin_normal;   // 頂点データ
    //   layout (location = 2) in vec3 vin_color;    // 頂点データ
    //   layout (location = 3) in mat4 inst_data;    // インスタンスデータ
    {
      // 頂点データのバインディング(binding=0)
      gpb.m_vertex_input_bindings.clear();
      {
        VkVertexInputBindingDescription bnd = { };
        bnd.binding = 0;
        // record sizeは最初の頂点バッファのものを使う。残りの頂点バッファの
        // record sizeは同じである必要がある。
        bnd.stride = m_b.m_vertex_instance[0].m_vertex->get_record_size();
        bnd.inputRate = VK_VERTEX_INPUT_RATE_VERTEX; /* 頂点データ */
        gpb.m_vertex_input_bindings.push_back(std::move(bnd));
      }
      // インスタンスデータのバインディング(binding=1)
      if (m_b.m_vertex_instance[0].m_instance != nullptr) {
        VkVertexInputBindingDescription bnd = { };
        bnd.binding = 1;
        // record sizeは最初のインスタンスバッファのものを使う。残りのインス
        // タンスバッファのrecord sizeは同じである必要がある。
        bnd.stride = m_b.m_vertex_instance[0].m_instance->get_record_size();
        bnd.inputRate = VK_VERTEX_INPUT_RATE_INSTANCE; /*インスタンス */
        gpb.m_vertex_input_bindings.push_back(std::move(bnd));
          // layout (location=??) のbindingを用意
      }
    }
    // 頂点属性のオフセットとフォーマットを指定
    {
      gpb.m_vertex_input_attributes.clear();
      uint32_t offset = 0;
      uint32_t location = 0;
      auto add_attr_float = [&](uint32_t binding, VkFormat format,
        uint32_t offset_diff) {
        // layout (location=?) の頂点属性のオフセットと
        // フォーマットを指定する。
        VKE_LOG_DEBUG("add_attr_float: ", location, " ", format);
        gpb.m_vertex_input_attributes.push_back({
          .location = location,
          .binding = binding,
          .format = format,
          .offset = offset,
        });
        location += 1;
        offset += offset_diff;
      };
      offset = 0;
      vke_resource_ptr const& vert = m_b.m_vertex_instance[0].m_vertex;
      auto const& vert_fmt = vert->get_field_format();
      auto const& vert_size = vert->get_field_size();
      for (size_t fi = 0; fi < vert_fmt.size(); ++fi) {
        add_attr_float(0, vert_fmt[fi], vert_size[fi]);
      }
      offset = 0;
      vke_resource_ptr const& inst = m_b.m_vertex_instance[0].m_instance;
      if (inst != nullptr) {
        auto const& inst_fmt = inst->get_field_format();
        auto const& inst_size = inst->get_field_size();
        for (size_t fi = 0; fi < inst_fmt.size(); ++fi) {
          add_attr_float(1, inst_fmt[fi], inst_size[fi]);
        }
      }
    }
    {
      // シェーダを指定
      gpb.m_shader_stages.clear();
      for (auto const& sm: m_shader_modules) {
        gpb.m_shader_stages.push_back({ sm.first, sm.second });
      }
    }
    {
      // 出力フォーマットの設定
      gpb.ci_rendering = rendering_ci;
      // m_color_blend_attachmentsが無指定なら、デフォルト値をセットする。
      if (gpb.m_color_blend_attachments.empty()) {
        for (auto const& _: rendering_ci.m_color_attachment_formats) {
          VkPipelineColorBlendAttachmentState att = { };
          // デフォルトではブレンド無効。有効にするには
          // m_color_blend_attachmentsを明示的にセットしておく。
          att.blendEnable = VK_FALSE;
          att.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT
            | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
          gpb.m_color_blend_attachments.push_back(att);
        }
      }
    }
    m_pipeline_graphics = std::make_shared<vke_pipeline_graphics>(device,
      m_pipeline_layout, gpb);
  }
}

void
vke_renderer_graphics::top_of_commands(size_t frame_idx, bool top_of_frame)
{
  vke_renderer_base::top_of_commands(frame_idx, top_of_frame);
  for (auto const& vertinst: m_b.m_vertex_instance) {
    // 頂点データとインスタンスデータの状態をリセットする。
    // メモ: !discard_dataのときは何もしないことになる。内容を保持する場合に
    // stage_maskをVK_PIPELINE_STAGE_TOP_OF_PIPE_BITにしてaccess_maskを
    // 0以外のままにするとvalidation errorが出るため。
    // TODO: これで正しいのか確認。
    auto reset_one = [&](vke_resource_ptr const& res) {
      if (res != nullptr) {
        bool const discard_data = res->is_transient() && top_of_frame;
        res->get_gpu_buffer(frame_idx)->reset_cur_state(!discard_data);
      }
    };
    reset_one(vertinst.m_index);
    reset_one(vertinst.m_vertex);
    reset_one(vertinst.m_instance);
  }
}

void
vke_renderer_graphics::transfer_data(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  vke_renderer_base::transfer_data(frame_idx, command_savelist);
  for (uint32_t vi = 0; vi < static_cast<uint32_t>(
    m_b.m_vertex_instance.size()); ++vi) {
    // 頂点データをステージングからGPUへコピーするvkCmdを積む。データを更新
    // しない限り最初の一回しかコピーは実行されない。
    if (m_b.m_vertex_instance[vi].m_index != nullptr) {
      m_b.m_vertex_instance[vi].m_index->transfer_if_modified(frame_idx,
        command_savelist);
    }
    m_b.m_vertex_instance[vi].m_vertex->transfer_if_modified(frame_idx,
      command_savelist);
    if (m_b.m_vertex_instance[vi].m_instance != nullptr) {
      // インスタンスデータをステージングからGPUへコピーするvkCmdを積む
      m_b.m_vertex_instance[vi].m_instance->transfer_if_modified(
        frame_idx, command_savelist);
    }
  }
}

void
vke_renderer_graphics::rendering_prepare(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  /* vke_renderer_base::rendering_prepareではディスクリプタにbindされるリソース
   * のメモリバリアとイメージのレイアウト遷移が積まれる。*/
  vke_renderer_base::rendering_prepare(frame_idx, command_savelist);
  /* 頂点とインスタンスデータのメモリバリアを積む。*/
  for (uint32_t vi = 0; vi < static_cast<uint32_t>(
    m_b.m_vertex_instance.size()); ++vi) {
    auto const& vi_data = m_b.m_vertex_instance[vi];
    if (vi_data.m_index != nullptr) {
      vke_buffer_ptr const& index_buf =
        vi_data.m_index->get_gpu_buffer(frame_idx);
      command_savelist.add(vke_buffer_memory_barrier(index_buf,
        VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, VK_ACCESS_INDEX_READ_BIT,
        command_savelist.get_queue_family_index()));
    }
    if (vi_data.m_vertex != nullptr) {
      vke_buffer_ptr const& vertex_buf =
        vi_data.m_vertex->get_gpu_buffer(frame_idx);
      command_savelist.add(vke_buffer_memory_barrier(vertex_buf,
        VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
        VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT,
        command_savelist.get_queue_family_index()));
    }
    if (vi_data.m_instance != nullptr) {
      vke_buffer_ptr const& instance_buf =
        vi_data.m_instance->get_gpu_buffer(frame_idx);
      command_savelist.add(vke_buffer_memory_barrier(instance_buf,
        VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
        VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT,
        command_savelist.get_queue_family_index()));
    }
  }
}

void
vke_renderer_graphics::rendering_draw(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  /* renderingの内側でvkCmdDraw等を実行する(command_savelistに積む)。*/
  {
    // グラフィックスパイプラインをバインドする処理を積む
    command_savelist.add(std::make_unique<vke_cmd_bind_pipeline>(
      VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline_graphics));
  }
  #if 0
  {
    // llvmpipe で vkCmdBeginRendering 前に push した push constant
    // が効かない問題があるもよう。このブロックを有効にすると描画直前
    // にも push するようになり、llvmpipeでも描画される。
    auto const& push_constants = get_push_constants();
    uint32_t offset = 0;
    for (size_t i = 0; i < push_constants.size(); ++i) {
      auto const& pc = push_constants[i];
      VKE_ASSERT(pc != nullptr);
      uint32_t const psize = pc->get_size();
      command_savelist.add(std::make_unique<vke_cmd_push_constants>(
        m_pipeline_layout, m_push_constant_stages[i], offset, psize,
        pc->get_data()));
      offset += vke_align(psize, 16u);
    }
  }
  #endif
  {
    auto& pfrd = m_per_frame_data[frame_idx];
    {
      // uniformのデスクリプタセットをバインド
      command_savelist.add(std::make_unique<vke_cmd_bind_descriptor_sets>(
        VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline_layout,
        pfrd.m_descset, 0, false, 0));
    }
  }
  for (auto const& vi: m_b.m_vertex_instance) {
    // TODO: 頂点データとインスタンスデータのバインドを一度にまとめる
    // 頂点データをバインドする
    command_savelist.add(std::make_unique<vke_cmd_bind_vertex_buffers>(
      0, vi.m_vertex->get_gpu_buffer(frame_idx), 0));
    vke_buffer_ptr const instance =
      (vi.m_instance != nullptr)
      ? vi.m_instance->get_gpu_buffer(frame_idx)
      : nullptr;
    uint32_t const instance_count =
      (instance != nullptr)
      ? static_cast<uint32_t>(vi.m_instance->get_record_count(frame_idx))
      : 1;
      // インスタンスデータを持たない場合はインスタンス数を1に固定する
    if (instance_count != 0) {
      // インスタンス数が0でないなら描画。
      if (instance != nullptr) {
        // インスタンスデータを持つのでbindする
        command_savelist.add(std::make_unique<vke_cmd_bind_vertex_buffers>(
          1, instance, 0));
      }
      if (vi.m_index != nullptr) {
        // indexを使う描画
        command_savelist.add(std::make_unique<vke_cmd_bind_index_buffer>(
          vi.m_index->get_gpu_buffer(frame_idx), 0, VK_INDEX_TYPE_UINT32));
        command_savelist.add(std::make_unique<vke_cmd_draw_indexed>(
          static_cast<uint32_t>(vi.m_index->get_record_count(frame_idx)),
          instance_count, 0, 0, 0));
      } else {
        // indexを使わない描画
        command_savelist.add(std::make_unique<vke_cmd_draw>(
          static_cast<uint32_t>(
            vi.m_vertex->get_record_count(frame_idx)),
          instance_count, 0, 0));
      }
    }
  }
}
