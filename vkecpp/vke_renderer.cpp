#include <vkecpp/vke_renderer.hpp>

void
vke_renderer_base::reinit_renderer(vke_surface_ptr const& surface,
  vke_device_ptr& device, vke_allocator_ptr& allocator,
  vke_descriptor_pool_ptr& descriptor_pool,
  size_t frames_num, VkExtent2D const& target_extent,
  VkExtent2D const& swapchain_extent,
  vke_pipeline_rendering_create_info const& rendering_ci,
  vke_compiler_ptr const& compiler)
{
  VKE_LOG_DEBUG("vke_renderer_base::reinit_renderer ", m_name);
  dep_device = device;
  dep_allocator = allocator;
  auto const& desc_bindings = get_descriptor_bindings();
  auto const& push_constants = get_push_constants();
  auto const& shaders = get_shaders();
  // 使用するバッファにアロケータをセットする。共有されているときは同じ
  // インスタンスに対し複数回呼ばれることがあるが問題ない。
  {
    for (auto& res: desc_bindings) {
      // uniformについてはデスクリプタセットに書き込むのに必要なためバッファ
      // を作る
      res->set_allocator(dep_allocator, frames_num, swapchain_extent);
    }
  }
  // シェーダをロードする。ディスクリプタがどのステージで使用されるか記録する。
  m_shader_modules.clear();
  m_descriptor_usage.clear();
  m_descriptor_usage.resize(desc_bindings.size());
  m_push_constant_stages.clear();
  m_push_constant_stages.resize(push_constants.size());
  {
    for (auto const& sh: shaders) {
      vke_shader_module_ptr sm = vke_load_shader(sh->m_source,
        VKE_ASSET_DIR, sh->m_filename, device, compiler, sh->m_shader_kind,
        sh->m_options);
      VkShaderStageFlagBits sstage = { };
      VkPipelineStageFlagBits pstage = { };
      switch (sh->m_shader_kind) {
        case shaderc_vertex_shader:
          sstage = VK_SHADER_STAGE_VERTEX_BIT;
          pstage = VK_PIPELINE_STAGE_VERTEX_SHADER_BIT;
          break;
        case shaderc_fragment_shader:
          sstage = VK_SHADER_STAGE_FRAGMENT_BIT;
          pstage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
          break;
        case shaderc_compute_shader:
          sstage = VK_SHADER_STAGE_COMPUTE_BIT;
          pstage = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
          break;
        default:
          throw std::logic_error(
            "vke_renderer_base: unknown shader kind");
          break;
      }
      if (m_shader_modules.find(sstage) != m_shader_modules.end()) {
        VKE_LOG_ERROR("vke_renderer_base: shader stage ", sstage,
          " is already loaded");
        VKE_ASSERT(false);
      }
      m_shader_modules[sstage] = sm;
      auto const& bindings = sm->get_bindings();
      for (auto const& bi: bindings) {
        // このbindingがどのシェーダで使用されているか、read/writeアクセス
        // があるかを記録する。
        VKE_ASSERT(bi.m_binding < m_descriptor_usage.size());
        auto& smu = m_descriptor_usage[bi.m_binding];
        smu.m_pipeline_stage_flags |= pstage;
        if (bi.m_readable) {
          smu.m_access_flags |= VK_ACCESS_SHADER_READ_BIT;
        }
        if (bi.m_writable) {
          smu.m_access_flags |= VK_ACCESS_SHADER_WRITE_BIT;
        }
      }
      // push constantに指定される値の合計サイズを計算する。
      uint32_t const total_push_contant_size = std::accumulate(
        push_constants.begin(), push_constants.end(), 0,
        [](uint32_t sum, vke_pod_value_ptr const& pc) {
          return sum + vke_align(pc->get_size(), 16u);
        }
      );
      auto const& push_constant_blocks = sm->get_push_constant_blocks();
      for (size_t i = 0; i < push_constant_blocks.size(); ++i) {
        // このpush constantがどのシェーダステージで使用されるかを記録する。
        auto const& pcb = push_constant_blocks[i];
        auto& pcbi = m_push_constant_stages[i];
        pcbi |= sstage;
        // シェーダが使用しているpush constantの範囲をカバーするだけのデータが
        // m_b.m_push_constantsに指定されているか確認する。
        VKE_VERIFY(pcb.m_offset + pcb.m_size <= total_push_contant_size,
          vke_concat("vke_renderer_base:", m_name, "push constant block",
            pcb.m_name, "exceeds total size of push constants"), 0);
      }
    }
  }
  // uniformのデスクリプタセットレイアウトを作る
  {
    std::vector<VkDescriptorType> desc_types(desc_bindings.size(),
      VK_DESCRIPTOR_TYPE_MAX_ENUM);
    for (uint32_t ui = 0;
      ui < static_cast<uint32_t>(desc_bindings.size()); ++ui) {
      for (auto const& sm: m_shader_modules) {
        auto const& bindings = sm.second->get_bindings();
        for (auto const& bi: bindings) {
          VKE_VERIFY(bi.m_binding < desc_types.size(), "no resource bound to "
            + std::to_string(ui), 0);
          if (bi.m_binding == ui) {
            desc_types[ui] = bi.m_type;
            break;
          }
        }
      }
    }
    vke_descriptor_set_layout::builder b = { };
    for (uint32_t ui = 0;
      ui < static_cast<uint32_t>(desc_bindings.size()); ++ui) {
      // このbindingがどのシェーダステージで使用されているかを調べる。
      VkDescriptorType desctype = VK_DESCRIPTOR_TYPE_MAX_ENUM;
      VkShaderStageFlags stage = 0;
      for (auto const& sm: m_shader_modules) {
        auto const& bindings = sm.second->get_bindings();
        for (auto const& bi: bindings) {
          if (bi.m_binding == ui) {
            stage |= sm.first;
            if (desctype == VK_DESCRIPTOR_TYPE_MAX_ENUM) {
              desctype = bi.m_type;
            } else if (desctype != bi.m_type) {
              VKE_LOG_ERROR("vke_renderer_base: binding ", ui,
                " has different descriptor types in different shaders");
              VKE_ASSERT(false);
            }
          }
        }
      }
      if (stage == 0) {
        VKE_LOG_WARN("vke_renderer_base: binding ", ui,
          " is not used in any shader stage");
        VKE_ASSERT(false);
      } else {
        b.add_binding(ui, desctype, stage);
      }
    }
    for (uint32_t ui = 0;
      ui < static_cast<uint32_t>(desc_bindings.size()); ++ui) {
      // ディスクリプタの型を記録する
      VKE_ASSERT(ui < m_descriptor_usage.size());
      m_descriptor_usage[ui].m_descriptor_type = desc_types[ui];
    }
    m_descset_layout =
      std::make_shared<vke_descriptor_set_layout>(dep_device, std::move(b));
  }
  m_per_frame_data.resize(frames_num);
  // デスクリプタセット(set=0)を作る
  for (size_t fri = 0; fri < frames_num; ++fri) {
    auto& pfrd = m_per_frame_data[fri];
    // デスクリプタセットm_descset_uniformをアロケート
    {
      pfrd.m_descset = std::make_shared<vke_descriptor_set>(
        vke_concat(m_name, fri), descriptor_pool, m_descset_layout);
      pfrd.m_update_descset = std::make_shared<vke_update_descriptor_set>(
        pfrd.m_descset);
    }
  }
  // パイプラインレイアウトを作る
  {
    vke_pipeline_layout::builder b = { };
    {
      // layout (set = 0, binding = ?) uniform ...
      b.m_descset_layouts.push_back(m_descset_layout);
    }
    {
      // layout (push_constant) uniform ...
      b.m_push_constants.reserve(push_constants.size());
      uint32_t push_constant_offset = 0;
      for (size_t i = 0; i < push_constants.size(); ++i) {
        auto const& pc = push_constants[i];
        VKE_ASSERT(pc != nullptr);
        b.m_push_constants.push_back({
          .stageFlags = m_push_constant_stages[i],
          .offset = push_constant_offset,
          .size = pc->get_size(),
        });
        push_constant_offset += vke_align(pc->get_size(), 16u);
      }
    }
    m_pipeline_layout = std::make_shared<vke_pipeline_layout>(device,
      std::move(b));
  }
}

void
vke_renderer_base::top_of_commands(size_t frame_idx, bool top_of_frame)
{
  // コマンドバッファの先頭で呼ばれる。使用しているimageとbufferの状態を
  // リセットする。
  auto const& desc_bindings = get_descriptor_bindings();
  auto& pfrd = m_per_frame_data[frame_idx];
  {
    for (uint32_t ui = 0;
      ui < static_cast<uint32_t>(desc_bindings.size()); ++ui) {
      auto const& res = desc_bindings[ui];
      bool const discard_data = res->is_transient() && top_of_frame;
      auto const buf = res->get_gpu_buffer(frame_idx);
      if (buf != nullptr) {
        buf->reset_cur_state(!discard_data);
      }
      auto const img = res->get_gpu_image(frame_idx);
      if (img != nullptr) {
        img->reset_cur_state(!discard_data);
      }
    }
  }
}

void
vke_renderer_base::transfer_data(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  auto const& desc_bindings = get_descriptor_bindings();
  auto& pfrd = m_per_frame_data[frame_idx];
  {
    // ディスクリプタの各バインディングにバッファ参照をセットするための関数オブ
    // ジェクトを作る。
    // descriptor setは一つだけ(set=0のみ)使う。
    vke_update_descriptor_set& upd = *pfrd.m_update_descset;
    for (uint32_t ui = 0;
      ui < static_cast<uint32_t>(desc_bindings.size()); ++ui) {
      auto const& res = desc_bindings[ui];
      VKE_ASSERT(ui < m_descriptor_usage.size());
      auto& usage = m_descriptor_usage[ui];
      // layout (set = 0, binding = uidx) uniform ...
      res->write_descriptor_if_modified(upd, pfrd.m_descset, ui,
        usage.m_descriptor_type, usage.m_access_flags, frame_idx);
    }
    #ifdef VKE_RENDERER_DEBUG_DESCRIPTOR_SET
    VKE_LOG_DEBUG("vke_renderer_base: update descriptor set (if modified)",
      pfrd.m_descset->m_name, " for frame ", frame_idx);
    #endif
    // ディスクリプタへの更新が必要であれば更新する。この処理はcommand_savelist
    // に積むのではなく即時実行される。この処理はGPU上でそのdescriptor setを
    // 使用していないタイミングで実行されなければならない。
    (*pfrd.m_update_descset)(dep_device);
  }
  /* データをGPUへ送り、vkCmdを発行する(command_savelistに積む)。*/
  {
    // uniformをステージングからGPUへコピーするvkCmdを積む
    for (uint32_t ui = 0;
      ui < static_cast<uint32_t>(desc_bindings.size()); ++ui) {
      desc_bindings[ui]->transfer_if_modified(frame_idx, command_savelist);
    }
  }
}

void
vke_renderer_base::rendering_prepare(size_t frame_idx,
  vke_command_savelist_add_i& command_savelist)
{
  /* renderingの直前に呼ばれる。ディスクリプタにbindされるリソースの
   * メモリバリアを積み、イメージのレイアウト遷移をおこなう。*/
  auto const& desc_bindings = get_descriptor_bindings();
  {
    for (size_t i = 0; i < desc_bindings.size(); ++i) {
      auto const& res = desc_bindings[i];
      auto const& usage = m_descriptor_usage[i];
      auto const img = res->get_gpu_image(frame_idx);
      if (img != nullptr) {
        // 書き込みアクセスがあるならGENERALレイアウト
        VkImageLayout layout =
          (usage.m_access_flags & VK_ACCESS_SHADER_WRITE_BIT) != 0
          ? VK_IMAGE_LAYOUT_GENERAL
          : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        #if 0
        // 現状storage imageはサポートしていないのでREAD_ONLYになるはず。
        // -> storage image書き込みをサポートしたのでVK_IMAGE_LAYOUT_GENERAL
        // になるようになったためコメントアウト。
        VKE_ASSERT(layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        #endif
        command_savelist.add(vke_image_layout_transition(img, layout,
          usage.m_pipeline_stage_flags, usage.m_access_flags,
          command_savelist.get_queue_family_index()));
      }
      auto const buf = res->get_gpu_buffer(frame_idx);
      if (buf != nullptr) {
        vke_cmd_ptr cmd = vke_buffer_memory_barrier(buf,
          usage.m_pipeline_stage_flags, usage.m_access_flags,
          command_savelist.get_queue_family_index());
        #ifdef VKE_RENDERER_DEBUG_BUFFER_MEMORY_BARRIER
        if (cmd != nullptr) {
          VKE_LOG_TRACE("vke_renderer_base: buffer memory barrier",
            res->get_name());
        } else {
          VKE_LOG_TRACE("vke_renderer_base: buffer memory barrier",
            res->get_name(), "skpped");
        }
        #endif
        command_savelist.add(std::move(cmd));
      }
    }
  }
  /* push constantの値をpushする */
  {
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
}
