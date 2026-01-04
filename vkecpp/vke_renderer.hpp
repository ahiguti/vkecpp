#ifndef VKE_RENDERER_HPP
#define VKE_RENDERER_HPP

#include <vkecpp/vke_pipeline.hpp>
#include <vkecpp/vke_resource.hpp>
#include <numeric>
#include <map>

#undef VKE_RENDERER_DEBUG_DESCRIPTOR_SET
#undef VKE_RENDERER_DEBUG_BUFFER_MEMORY_BARRIER

struct vke_renderer_i : private noncopyable {
  virtual ~vke_renderer_i() { }
  // 描画に必要なリソースを初期化する。スワップチェーンが作成されるたびに
  // 呼ばれるので、複数回呼ばれることに注意。target_extentは描画対象の
  // imageサイズ、swapchain_extentはスワップチェーンのimageサイズ。
  virtual void reinit_renderer(vke_surface_ptr const& surface,
    vke_device_ptr& device, vke_allocator_ptr& allocator,
    vke_descriptor_pool_ptr& descriptor_pool, size_t frames_num,
    VkExtent2D const& target_extent, VkExtent2D const& swapchain_extent,
    vke_pipeline_rendering_create_info const& rendering_ci,
    vke_compiler_ptr const& compiler) = 0;
  // 毎フレーム呼ばれる。コマンドバッファの先頭で呼ばれる。imageとbufferを
  // リセットするために使う。is_frame_topならフレームの先頭、そうでないなら
  // 転送とgraphicsのように複数のsubmitに分かれていて、その先頭以外のsubmit
  // であることを示す。
  virtual void top_of_commands(size_t frame_idx, bool top_of_frame) = 0;
  // 毎フレーム呼ばれる。transferキューに送られるコマンドを積む。
  virtual void transfer_data(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) = 0;
  // 毎フレーム呼ばれる。レンダリングの前に呼ばれる。
  virtual void rendering_prepare(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) = 0;
  // 毎フレーム呼ばれる。レンダリングの中で呼ばれる。
  virtual void rendering_draw(size_t frame_index,
    vke_command_savelist_add_i& command_savelist) = 0;
};
typedef std::shared_ptr<vke_renderer_i> vke_renderer_ptr;

/* POD型の値のインタフェース。push constantにセットする値を保持するために使う。*/
struct vke_pod_value_i : private noncopyable {
  virtual ~vke_pod_value_i() { }
  virtual uint32_t get_size() const noexcept = 0;
  virtual void const *get_data() noexcept = 0;
};
typedef std::shared_ptr<vke_pod_value_i> vke_pod_value_ptr;

template <typename T> struct vke_pod_value : vke_pod_value_i {
  static_assert(std::is_trivially_copyable<T>::value,
    "vke_pod_value: T must be trivially copyable");
  /*
  static_assert(std::is_trivially_constructible_v<T>,
    "vke_pod_value: T must be trivially constructible");
  */
  static_assert(std::is_trivially_destructible<T>::value,
    "vke_pod_value: T must be trivially destructible");
  static_assert(std::is_standard_layout<T>::value,
    "vke_pod_value: T must be standard layout");
  vke_pod_value() { }
  vke_pod_value(T const& value) : m_value(value) { }
  virtual uint32_t get_size() const noexcept override {
    return static_cast<uint32_t>(sizeof(T));
  }
  virtual void const *get_data() noexcept override {
    return &m_value;
  }
  T m_value = { };
};

/** computeとgraphicsに共通の処理をおこなうクラス。*/
struct vke_renderer_base : public vke_renderer_i {
  vke_renderer_base(std::string const& name)
    : m_name(name) { }
protected:
  // in-flightフレーム数(バッファリング数)だけ作られ保持されるデータ
  struct per_frame_data {
    // uniform等のdescriptor set。set=0しか使わないので一つだけ。
    vke_descriptor_set_ptr m_descset = { };
    // 現在descriptor setにbindされているリソースを保持する。
    vke_update_descriptor_set_ptr m_update_descset = { };
  };
  struct descriptor_usage {
    VkPipelineStageFlags m_pipeline_stage_flags = 0;
    VkAccessFlags m_access_flags = 0;
    VkDescriptorType m_descriptor_type = VK_DESCRIPTOR_TYPE_MAX_ENUM;
  };
protected:
  std::string m_name; // デバッグしやすいように名前をつける。
  vke_device_ptr dep_device = { };
  vke_allocator_ptr dep_allocator = { };
  // 頂点シェーダ、フラグメントシェーダのコンパイルされたバイナリを保持する。
  std::map<VkShaderStageFlagBits, vke_shader_module_ptr> m_shader_modules
    = { };
  // 各ディスクリプタのbindingがどのシェーダステージで使用されるかを保持する。
  std::vector<descriptor_usage> m_descriptor_usage = { };
  // 各push constant blockがどのシェーダステージで使用されるかを保持する。
  std::vector<VkPipelineStageFlags> m_push_constant_stages = { };
  vke_pipeline_layout_ptr m_pipeline_layout = { };
  vke_descriptor_set_layout_ptr m_descset_layout = { };
  std::vector<per_frame_data> m_per_frame_data = { };
protected:
  virtual std::vector<vke_resource_ptr> const& get_descriptor_bindings()
    const noexcept = 0;
  virtual std::vector<vke_pod_value_ptr> const& get_push_constants()
    const noexcept = 0;
  virtual std::vector<vke_shader_source_ptr> const& get_shaders()
    const noexcept = 0;
  virtual void reinit_renderer(vke_surface_ptr const& surface,
    vke_device_ptr& device, vke_allocator_ptr& allocator,
    vke_descriptor_pool_ptr& descriptor_pool,
    size_t frames_num, VkExtent2D const& target_extent,
    VkExtent2D const& swapchain_extent,
    vke_pipeline_rendering_create_info const& rendering_ci,
    vke_compiler_ptr const& compiler)
    override;
  virtual void top_of_commands(size_t frame_idx, bool top_of_frame)
    override;
  virtual void transfer_data(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
  virtual void rendering_prepare(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
};

#endif
