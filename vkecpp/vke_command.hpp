#ifndef VKE_COMMAND_HPP
#define VKE_COMMAND_HPP

#include <vkecpp/vke_command_buffer.hpp>
#include <vkecpp/vke_pipeline.hpp>

struct vke_cmd_i {
  virtual ~vke_cmd_i() { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const = 0;
};
typedef std::unique_ptr<vke_cmd_i> vke_cmd_ptr;

// vke_command_savelistにコマンドを追加することだけができるインターフェース
struct vke_command_savelist_add_i {
  virtual ~vke_command_savelist_add_i() { }
  virtual void add(vke_cmd_ptr&& cmd) = 0;
  virtual uint32_t get_queue_family_index() const noexcept = 0;
};

// vkCmd...のリストを保持するクラス。コマンドが参照しているリソースはGPU側で
// 処理が完了するまで解放することができないので、それまでの間はこのリストに
// 保持しておき、GPU側処理完了のfenceを受けとったらこのリストを解放する、
// という使い方をする。
struct vke_command_savelist : public vke_command_savelist_add_i {
  virtual void add(vke_cmd_ptr&& cmd) override;
  void clear() { m_cmds.clear(); }
  uint32_t get_queue_family_index() const noexcept override {
    return m_queue_family_index;
  }
  void set_queue_family_index(uint32_t queue_family_index)
    { m_queue_family_index = queue_family_index; }
  std::vector<vke_cmd_ptr> m_cmds;
private:
  uint32_t m_queue_family_index = VK_QUEUE_FAMILY_IGNORED;
};

struct vke_cmd_copy_buffer : public vke_cmd_i {
  vke_cmd_copy_buffer(vke_buffer_ptr const& src, size_t src_offset,
    vke_buffer_ptr const& dst, size_t dst_offset, size_t size)
    ;
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
  VkBufferCopy m_copy = { };
private:
  vke_buffer_ptr const m_src = { };
  vke_buffer_ptr const m_dst = { };
};
typedef std::unique_ptr<vke_cmd_copy_buffer> vke_cmd_copy_buffer_ptr;

struct vke_cmd_copy_buffer_to_image : public vke_cmd_i {
  vke_cmd_copy_buffer_to_image(vke_buffer_ptr const& src,
    vke_image_ptr const& dst, VkBufferImageCopy const& image_copy)
    : m_src(src), m_dst(dst), m_image_copy(image_copy) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  vke_buffer_ptr const m_src = { };
  vke_image_ptr const m_dst = { };
  VkBufferImageCopy m_image_copy = { };
};
typedef std::unique_ptr<vke_cmd_copy_buffer> vke_cmd_copy_buffer_ptr;

struct vke_cmd_bind_pipeline : public vke_cmd_i {
  vke_cmd_bind_pipeline(VkPipelineBindPoint bindpoint,
    vke_pipeline_ptr const& pipeline) 
    : m_bindpoint(bindpoint), m_pipeline(pipeline) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  VkPipelineBindPoint const m_bindpoint = { };
  vke_pipeline_ptr const m_pipeline = { };
};
typedef std::unique_ptr<vke_cmd_bind_pipeline> vke_cmd_bind_pipeline_ptr;

struct vke_cmd_bind_vertex_buffers : public vke_cmd_i {
  vke_cmd_bind_vertex_buffers(uint32_t firstbinding,
    vke_buffer_ptr const& buffer, size_t offset)
    ;
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  uint32_t const m_firstbinding = 0;
  vke_buffer_ptr const m_buffer = { };
  VkDeviceSize const m_offset = 0;
};
typedef std::unique_ptr<vke_cmd_bind_vertex_buffers>
  vke_cmd_bind_vertex_buffers_ptr;

struct vke_cmd_bind_index_buffer : public vke_cmd_i {
  vke_cmd_bind_index_buffer(vke_buffer_ptr const& buffer, size_t offset,
    VkIndexType index_type)
    ;
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  vke_buffer_ptr const m_buffer = { };
  VkDeviceSize const m_offset = 0;
  VkIndexType const m_index_type = VK_INDEX_TYPE_UINT32;
};
typedef std::unique_ptr<vke_cmd_bind_index_buffer>
  vke_cmd_bind_index_buffer_ptr;

struct vke_cmd_push_constants : public vke_cmd_i {
  vke_cmd_push_constants(vke_pipeline_layout_ptr const& layout,
    VkShaderStageFlags stage_flags, uint32_t offset, uint32_t size,
    void const* data)
    : m_layout(layout), m_stage_flags(stage_flags),
      m_offset(offset), m_data(static_cast<char const *>(data),
        static_cast<char const *>(data) + size) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  vke_pipeline_layout_ptr const m_layout = { };
  VkShaderStageFlags const m_stage_flags = 0;
  uint32_t const m_offset = 0;
  std::vector<char> m_data = { };
};
typedef std::unique_ptr<vke_cmd_push_constants>
  vke_cmd_push_constants_ptr;

struct vke_cmd_bind_descriptor_sets : public vke_cmd_i {
  vke_cmd_bind_descriptor_sets(VkPipelineBindPoint bindpoint,
    vke_pipeline_layout_ptr const& layout,
    vke_descriptor_set_ptr const& descriptor_set, uint32_t firstset,
    bool is_dynamic = false, uint32_t dynamic_offset = 0)
    : m_bindpoint(bindpoint), m_layout(layout),
      m_descriptor_set(descriptor_set), m_firstset(firstset),
      m_is_dynamic(is_dynamic), m_dynamic_offset(dynamic_offset) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  VkPipelineBindPoint const m_bindpoint = { };
  vke_pipeline_layout_ptr const m_layout = { };
  vke_descriptor_set_ptr const m_descriptor_set = { };
  uint32_t const m_firstset = 0;
  bool const m_is_dynamic = false;
  uint32_t const m_dynamic_offset = 0;
};
typedef std::unique_ptr<vke_cmd_bind_descriptor_sets>
  vke_cmd_bind_descriptor_sets_ptr;

struct vke_cmd_dispatch : public vke_cmd_i {
  vke_cmd_dispatch(uint32_t group_count_x,
    uint32_t group_count_y, uint32_t group_count_z)
    : m_group_count_x(group_count_x), m_group_count_y(group_count_y),
      m_group_count_z(group_count_z) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  uint32_t const m_group_count_x = 0;
  uint32_t const m_group_count_y = 0;
  uint32_t const m_group_count_z = 0;
};
typedef std::unique_ptr<vke_cmd_dispatch> vke_cmd_dispatch_ptr;

struct vke_cmd_draw : public vke_cmd_i {
  vke_cmd_draw(uint32_t vertex_count, uint32_t instance_count,
    uint32_t first_vertex, uint32_t first_instance)
    : m_vertex_count(vertex_count), m_instance_count(instance_count),
      m_first_vertex(first_vertex), m_first_instance(first_instance) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  uint32_t const m_vertex_count = 0;
  uint32_t const m_instance_count = 0;
  uint32_t const m_first_vertex = 0;
  uint32_t const m_first_instance = 0;
};
typedef std::unique_ptr<vke_cmd_draw> vke_cmd_draw_ptr;

struct vke_cmd_draw_indexed : public vke_cmd_i {
  vke_cmd_draw_indexed(uint32_t index_count, uint32_t instance_count,
    uint32_t first_index, int32_t vertex_offset, uint32_t first_instance)
    : m_index_count(index_count), m_instance_count(instance_count),
      m_first_index(first_index), m_vertex_offset(vertex_offset),
      m_first_instance(first_instance) { }
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  uint32_t const m_index_count = 0;
  uint32_t const m_instance_count = 0;
  uint32_t const m_first_index = 0;
  int32_t const m_vertex_offset = 0;
  uint32_t const m_first_instance = 0;
};
typedef std::unique_ptr<vke_cmd_draw_indexed> vke_cmd_draw_indexed_ptr;

struct vke_cmd_pipeline_barrier : public vke_cmd_i {
  vke_cmd_pipeline_barrier(VkPipelineStageFlags src_stage_mask,
    VkPipelineStageFlags dst_stage_mask,
    std::initializer_list<VkMemoryBarrier> const& memory_barriers,
    std::initializer_list<VkBufferMemoryBarrier> const& buffer_barriers,
    std::initializer_list<vke_buffer_ptr> const& buffers,
    std::initializer_list<VkImageMemoryBarrier> const& image_barriers,
    std::initializer_list<vke_image_ptr> const& images);
  virtual void operator ()(vke_command_buffer_ptr const& command_buffer)
    const override;
private:
  VkPipelineStageFlags m_src_stage_mask = { };
  VkPipelineStageFlags m_dst_stage_mask = { };
  std::vector<VkMemoryBarrier> m_memory_barriers = { };
  std::vector<VkBufferMemoryBarrier> m_buffer_barriers = { };
  std::vector<vke_buffer_ptr> m_buffers = { };
  std::vector<VkImageMemoryBarrier> m_image_barriers = { };
  std::vector<vke_image_ptr> m_images = { };
};
typedef std::unique_ptr<vke_cmd_pipeline_barrier>
  vke_cmd_pipeline_barrier_ptr;

vke_cmd_ptr
vke_buffer_memory_barrier(vke_buffer_ptr const& buffer,
  VkPipelineStageFlags next_stage_mask, VkAccessFlags next_access_mask,
  uint32_t next_queue_family_index)
;

vke_cmd_ptr
vke_image_layout_transition(vke_image_ptr const& image,
  VkImageLayout next_layout, VkPipelineStageFlags next_stage_mask,
  VkAccessFlags next_access_mask, uint32_t next_queue_family_index)
;

#endif
