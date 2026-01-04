#include <vkecpp/vke_descriptor.hpp>

void
vke_descriptor_set_layout::builder::add_binding(uint32_t binding,
  VkDescriptorType ty, VkShaderStageFlags stage)
{
  // ディスクリプタセットレイアウト内のバインディングポイントを定義する。
  // bindingはディスクリプタセット内のバインディングポイントのインデックス
  // を指定する。tyはバインドされるリソースのタイプを指定する。ユニフォー
  // ムバッファならVK_DESCRIPTOR_TYPE_UNIFORM_BUFFER。
  // stageはバインディングポイントが使用されるシェーダーステージを指定
  // する。頂点シェーダのみならVK_SHADER_STAGE_VERTEX_BIT。
  m_bindings.push_back({
    .binding = binding,
    .descriptorType = ty,
    .descriptorCount = 1,
    .stageFlags = stage,
  });
}

vke_descriptor_set_layout::vke_descriptor_set_layout(
  vke_device_ptr const& dep_device, builder&& b)
  : dep_device(dep_device)
{
  VkDescriptorSetLayoutCreateInfo ci = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
    .bindingCount = static_cast<uint32_t>(b.m_bindings.size()),
    .pBindings = b.m_bindings.data(),
  };
  VKE_LOG_TRACE("vkCreateDescriptorSetLayout bindingCount=",
    ci.bindingCount);
  VKE_CHECK_VK(vkCreateDescriptorSetLayout(dep_device->get(), &ci, nullptr,
    &m_layout));
}

vke_descriptor_set_layout::~vke_descriptor_set_layout()
{
  if (m_layout != VK_NULL_HANDLE) {
    vkDestroyDescriptorSetLayout(dep_device->get(), m_layout, nullptr);
  }
}

vke_descriptor_pool::vke_descriptor_pool(vke_device_ptr const& dep_device,
  builder const& b)
  : dep_device(dep_device)
{
  /* 個別にdescriptorsetを解放できるようにはしないので
   VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BITはセットしない。*/
  VkDescriptorPoolCreateInfo ci = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
    .maxSets = b.m_max_sets,
    .poolSizeCount = static_cast<uint32_t>(b.m_sizes.size()),
    .pPoolSizes = b.m_sizes.data(),
  };
  VKE_CHECK_VK(vkCreateDescriptorPool(dep_device->get(), &ci, nullptr,
    &m_pool));
}

vke_descriptor_pool::~vke_descriptor_pool()
{
  if (m_pool != VK_NULL_HANDLE) {
    vkDestroyDescriptorPool(dep_device->get(), m_pool, 0);
  }
}

vke_descriptor_set::vke_descriptor_set(std::string const& name,
  vke_descriptor_pool_ptr const& dep_pool,
  vke_descriptor_set_layout_ptr const& dep_layout)
  : dep_pool(dep_pool), dep_layout(dep_layout), m_name(name)
{
  VkDescriptorSetLayout layout = dep_layout->get();
  VkDescriptorSetAllocateInfo ai = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
    .pNext = nullptr,
    .descriptorPool = dep_pool->get(),
    .descriptorSetCount = 1,
    .pSetLayouts = &layout,
  };
  VKE_CHECK_VK(vkAllocateDescriptorSets(dep_pool->dep_device->get(), &ai,
    &m_desc_set));
}

vke_descriptor_set::~vke_descriptor_set()
{
  /* 個別に解放できるようにしていないので、vkFreeDescriptorSetsで解放
     しない。descriptor poolが破棄されるときにまとめて解放される。そのため
     dep_poolとして強参照を保持する。*/
}

bool
vke_update_descriptor_set::write_descriptor_if_modified::buffer_info::operator ==(
  buffer_info const& other) const
{
  return m_buffer == other.m_buffer &&
         m_offset == other.m_offset &&
         m_range == other.m_range;
}

bool
vke_update_descriptor_set::write_descriptor_if_modified::image_info::operator ==(
  image_info const& other) const
{
  return m_sampler == other.m_sampler &&
         m_image_view == other.m_image_view;
}

void
vke_update_descriptor_set::set_entry_if_modified(write_descriptor_if_modified&& e)
{
  size_t const bnd = e.m_binding;
  if (m_entries.size() <= bnd) {
    m_entries.resize(bnd + 1);
  }
  auto const& entry = m_entries[bnd];
  VKE_ASSERT(entry.m_type == VkDescriptorType() ||
    entry.m_type == e.m_type);
  if (entry.m_buffer_info != e.m_buffer_info ||
      entry.m_image_info != e.m_image_info ||
      entry.m_type != e.m_type) {
    m_entries[bnd] = std::move(e);
    m_entries[bnd].m_modified = true;
    #ifdef VKE_DESCRIPTOR_DEBUG_UPDATE
    VKE_LOG_DEBUG("vke_update_descriptor_set: ",
      m_dst_set->m_name, " binding=", bnd,
      "size=", m_entries[bnd].m_buffer_info.m_range,
      " modified.");
    #endif
  } else {
    #ifdef VKE_DESCRIPTOR_DEBUG_UPDATE
    VKE_LOG_DEBUG("vke_update_descriptor_set: ",
      m_dst_set->m_name, " binding=", e.m_binding,
      " not modified.");
    #endif
  }
}

void
vke_update_descriptor_set::set_buffer_if_modified(uint32_t binding,
  VkDescriptorType typ,
  vke_buffer_ptr const& buffer, VkDeviceSize offset, VkDeviceSize range)
{
  VKE_ASSERT(
    typ == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
    typ == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
    typ == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
    typ == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC);
  #ifdef VKE_DESCRIPTOR_DEBUG_UPDATE
  VKE_LOG_DEBUG("set_buffer_if_modified: ",
    m_dst_set->m_name, "binding=", binding,
    "type=", typ, "buffer=", vke_get(buffer),
    "buffersize=", buffer->size(),
    "offset=", offset, "range=", range);
  #endif
  write_descriptor_if_modified e = {
    .m_type = typ,
    .m_access = 0,
    .m_binding = binding,
    .m_buffer_info = {
      .m_buffer = buffer,
      .m_offset = offset,
      .m_range = range,
    },
  };
  set_entry_if_modified(std::move(e));
}

void
vke_update_descriptor_set::set_image_sampler_if_modified(uint32_t binding,
  VkDescriptorType typ,
  VkAccessFlags access, vke_image_view_ptr const& image_view,
  vke_sampler_ptr const& sampler)
{
  VKE_ASSERT(
    typ == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
    typ == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
    typ == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
  write_descriptor_if_modified e = {
    .m_type = typ,
    .m_access = access,
    .m_binding = binding,
    .m_image_info = {
      .m_sampler = sampler,
      .m_image_view = image_view,
    },
  };
  set_entry_if_modified(std::move(e));
}

void
vke_update_descriptor_set::operator ()(vke_device_ptr const& device)
{
  m_write_entries_arr.clear();
  m_write_entries.clear();
  // 実行が完了するまでハンドルが無効化されないよう保持されるように、
  // m_write_entriesにセットする。それらのハンドルを参照する
  // VkDescriptorBufferInfoとVkDescriptorImageInfoを用意する。
  for (size_t i = 0; i < m_entries.size(); ++i) {
    auto& e = m_entries[i];
    if (e.m_modified == false) {
      continue;
    }
    write_entry we = {
      .m_write_descriptor_set = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = vke_get(m_dst_set),
        .dstBinding = e.m_binding,
        .descriptorCount = 1,
        .descriptorType = e.m_type,
      },
    };
    auto const t = we.m_write_descriptor_set.descriptorType;
    if (t == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
        t == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) {
      we.m_buffer_info = {
        .buffer = vke_get(e.m_buffer_info.m_buffer),
        .offset = e.m_buffer_info.m_offset,
        .range = e.m_buffer_info.m_range,
      };
    } else if (t == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
               t == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
               t == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
      we.m_image_info = {
        .sampler = vke_get(e.m_image_info.m_sampler),
        .imageView = vke_get(e.m_image_info.m_image_view),
        .imageLayout = (e.m_access & VK_ACCESS_SHADER_WRITE_BIT)
          ? VK_IMAGE_LAYOUT_GENERAL
          : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
      };
      if (t == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
        we.m_image_info.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
      }
    } else {
      VKE_ASSERT(false); // 未実装
      continue;
    }
    m_write_entries.push_back(std::move(we));
  }
  if (m_write_entries.empty()) {
    return;
  }
  // 連続領域にVkWriteDescriptorSetを作る。(m_write_entries_arr)
  for (size_t i = 0; i < m_write_entries.size(); ++i) {
    auto const& we = m_write_entries[i];
    VkWriteDescriptorSet w = we.m_write_descriptor_set; // copy
    if (we.m_buffer_info.buffer != VK_NULL_HANDLE) {
      w.pBufferInfo = &we.m_buffer_info;
    }
    if (we.m_image_info.imageView != VK_NULL_HANDLE ||
        we.m_image_info.sampler != VK_NULL_HANDLE) {
      w.pImageInfo = &we.m_image_info;
    }
    m_write_entries_arr.push_back(w);
  }
  #ifdef VKE_DESCRIPTOR_DEBUG_UPDATE
  VKE_LOG_TRACE("vke_update_descriptor_set:", m_dst_set->m_name,
    ":", m_write_entries_arr.size(), " entries to update.");
  #endif
  vkUpdateDescriptorSets(device->get(),
    static_cast<uint32_t>(m_write_entries_arr.size()),
    &m_write_entries_arr[0], 0, nullptr);
  #ifdef VKE_DESCRIPTOR_DEBUG_UPDATE
  for (size_t i = 0; i < m_entries.size(); ++i) {
    auto& e = m_entries[i];
    if (e.m_buffer_info.m_buffer != nullptr) {
      VKE_LOG_TRACE("vke_update_descriptor_set: m_entries updated",
        m_dst_set->m_name, "binding=", i,
        "buffer=", vke_get(e.m_buffer_info.m_buffer),
        "buffersize=", e.m_buffer_info.m_buffer->size(),
        "offset=", e.m_buffer_info.m_offset,
        "range=", e.m_buffer_info.m_range);
    }
    e.m_modified = false; // 更新済み
  }
  for (size_t i = 0; i < m_write_entries_arr.size(); ++i) {
    auto& we = m_write_entries_arr[i];
    if (we.pBufferInfo != VK_NULL_HANDLE) {
      VKE_LOG_TRACE("vke_update_descriptor_set: m_write_entries_arr updated",
        "dstSet=", we.dstSet, "i=", i, "buffer=", we.pBufferInfo->buffer,
        "offset=", we.pBufferInfo->offset,
        we.pBufferInfo->range);
    } else if (we.pImageInfo != VK_NULL_HANDLE) {
      VKE_LOG_TRACE("vke_update_descriptor_set: m_write_entries_arr updated",
        "dstSet=", we.dstSet, "i=", i, "sampler=", we.pImageInfo->sampler);
    } else {
      VKE_LOG_TRACE("vke_update_descriptor_set: m_write_entries_arr updated",
        "dstSet=", we.dstSet, "unknown type", "i=", i);
    }
  }
  #endif
  // バッファなどのハンドルはm_entriesに保持しているので、
  // m_writesやm_write_entriesは消しても無効化されることはない。
  // m_entriesは描画完了のfenceが来るまでは消してはならない。
  m_write_entries_arr.clear();
  m_write_entries.clear();
}
