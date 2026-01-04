#ifndef VKE_RESOURCE_HPP
#define VKE_RESOURCE_HPP

#include <vkecpp/vke_command.hpp>
#include <vkecpp/vke_format.hpp>

// GPU上のリソースのインタフェース。uniformバッファ、sampler、頂点bufferなど。
// このインタフェースを実装するクラスのインスタンスは、Vulkanのインスタンス
// 無しに作成でき、set_allocator()を呼ぶとVulkanのリソースが作成される。
struct vke_resource_i : private noncopyable {
  struct scoped_map_memory;
  virtual ~vke_resource_i() { }
  // リソースの名前を返す。デバッグ用。
  virtual std::string get_name() const = 0;
  // リソースがCPUやシェーダから頻繁に更新されるものであるかどうかを返す。true
  // のとき、vke_resource_iインスタンスが保持するVulkanリソース(buffer,
  // image等)はin-flight frame数だけ用意され、内容が変更される場合にもvulkan
  // リソースは作り直されず、同じリソースに内容が上書きされる。falseのときは、
  // 内容が更新されるたびにvulkanリソースが(内容が上書きされるのではなく)作り
  // 直される。
  virtual bool is_frequently_updated() const = 0;
  // フレームをまたいでデータを保持する必要が無いならtrue。
  // is_frequently_updated()と同じ意味かもしれない。統合を検討。
  virtual bool is_transient() const = 0;
  // このリソースがCPUからのデータ転送先になることを知らせる。
  // vke_resource_cpu_bufferの転送先としてセットされた場合に使われる。
  virtual void set_usage_transfer_dst() = 0;
  // アロケータをセットする。Vulkanのリソースが作成される。frames_numは
  // in-flight frame数(バッファリング数)。リソースが複数パイプラインから
  // 共有される場合には複数回呼ばれることがある。
  virtual void set_allocator(vke_allocator_ptr const& allocator,
    size_t frames_num, VkExtent2D const& sc_extent) = 0;
  // ディスクリプタセットの指定されたbindingにリソースをセットする。以前に
  // そのbindingにセットされたのと同じリソースである場合は何もしない。
  virtual void write_descriptor_if_modified(
    vke_update_descriptor_set& update_descset,
    vke_descriptor_set_ptr const& descset, uint32_t binding,
    VkDescriptorType desctype, VkAccessFlags access, size_t frame_idx) = 0;
  // CPUからGPUへデータ転送が必要な場合に転送コマンドをcommand_savelistに
  // 追加する。
  virtual void transfer_if_modified(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) = 0;
  // GPU側のリソースをいくつ持っているかを返す。頻繁に更新されるタイプのときは
  // in-flight frame数、そうでないときは1を返す。
  virtual size_t get_num_in_flight_copies() const = 0;
  // GPU側のバッファを返す。GPU側がimageのときはnullptrを返す。
  virtual vke_buffer_ptr get_gpu_buffer(size_t frame_idx) const = 0;
  // GPU側のimageを返す。GPU側bufferのときはnullptrを返す。
  virtual vke_image_ptr get_gpu_image(size_t frame_idx) const = 0;
  // GPU側のimage viewを返す。image viewではないリソースのときはnullptrを返す。
  virtual vke_image_view_ptr get_gpu_image_view(size_t frame_idx) const = 0;
  // レコードのフォーマットを返す。ただしuniformのときは空。
  virtual std::vector<VkFormat> const& get_field_format() const = 0;
  // レコードの各フィールドのオフセットを返す。
  virtual std::vector<uint32_t> const& get_field_offset() const = 0;
  // レコードの各フィールドの大きさを返す。
  virtual std::vector<uint32_t> const& get_field_size() const = 0;
  // レコードの大きさを返す。
  virtual uint32_t get_record_size() const = 0;
  // レコード数を返す。
  virtual size_t get_record_count(size_t frame_idx) const = 0;
  // 最後にset_record_count()でセットされたレコード数を返す。
  virtual size_t get_latest_record_count() const = 0;
  // レコード数をセットする。truncate_if_possibleがfalseのときは、
  // 現在割り当てられた長さより小さい値を指定した場合は再割り当てされない。
  // imageのときは、extentから計算したレコード数と一致する値を指定しな
  // ければならず、サイズを変更するためには使用できないので、imageの
  // リサイズにはset_image_extent()を使う。
  virtual void set_record_count(size_t frame_idx, size_t record_count,
    bool truncate_if_possible) = 0;
  // 全frame_idxのimageサイズを変更する。bufferのときは使えない。
  virtual bool set_image_extent(VkExtent3D const& extent) = 0;
  // バッファの大きさを返す。レコードの大きさとレコード数の積。
  virtual size_t get_buffer_size(size_t frame_idx) const = 0;
  // データを書き込むためにバッファをmapする。データを書き込むことができる
  // のはデバイスが作成されてから。update_freqentlyがtrueのときは
  // 描画フレームごとに毎回書き込まないとダブルバッファリングの効果によって古い
  // データが残っているので注意。frame_idxは現在の描画対象のframeの
  // インデックス。だたしm_update_frequentlyがfalseのときはこの値は無視される。
  // map範囲が現在のバッファサイズより大きい場合はset_record_count()が呼ばれる。
  // truncate_flagがtrueのときは、map範囲より現在のバッファサイズのほうが大きい
  // 場合は切り詰められる。ただしupdate_frequentlyがtrueのときはこのフラグに
  // かかわらず切り詰められる。
  virtual void *map_memory(size_t frame_idx, size_t record_offset,
    size_t record_count, bool truncate_flag) = 0;
  // バッファをunmapする。直接呼ばずにscoped_map_memoryを使う。
  virtual void unmap_memory(size_t frame_idx) = 0;
};
typedef std::shared_ptr<vke_resource_i> vke_resource_ptr;

struct vke_resource_i::scoped_map_memory {
  scoped_map_memory(vke_resource_i& res,
    size_t frame_idx, size_t record_offset, size_t record_count,
    bool truncate_flag)
    : m_res(res), m_frame_idx(frame_idx),
      m_buf(m_res.map_memory(frame_idx, record_offset, record_count,
        truncate_flag)) {
  }
  ~scoped_map_memory() {
    m_res.unmap_memory(m_frame_idx);
  }
  void *get() const {
    return m_buf;
  }
private:
  vke_resource_i& m_res;
  size_t const m_frame_idx = 0;
  void *const m_buf = nullptr;
};

// vke_resource_noneは、何もしないリソース。
struct vke_resource_none : public vke_resource_i {
  virtual std::string get_name() const override;
  virtual bool is_frequently_updated() const override { return false; }
  virtual bool is_transient() const override { return false; }
  virtual void set_usage_transfer_dst() override { }
  virtual void set_allocator(vke_allocator_ptr const& allocator,
    size_t frames_num, VkExtent2D const& sc_extent) override { }
  virtual void write_descriptor_if_modified(
    vke_update_descriptor_set& update_descset,
    vke_descriptor_set_ptr const& descset, uint32_t binding,
    VkDescriptorType desctype, VkAccessFlags access, size_t frame_idx)
    override { }
  virtual void transfer_if_modified(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override { }
  virtual size_t get_num_in_flight_copies() const override { return 1; }
  virtual vke_buffer_ptr get_gpu_buffer(size_t frame_idx) const override {
    return nullptr;
  }
  virtual vke_image_ptr get_gpu_image(size_t frame_idx) const override {
    return nullptr;
  }
  virtual vke_image_view_ptr get_gpu_image_view(size_t frame_idx) const
    override {
    return nullptr;
  }
  virtual std::vector<VkFormat> const& get_field_format() const override;
  virtual std::vector<uint32_t> const& get_field_offset() const override;
  virtual std::vector<uint32_t> const& get_field_size() const override;
  virtual uint32_t get_record_size() const override { return 0; }
  virtual size_t get_record_count(size_t frame_idx) const override {
    return 0;
  }
  virtual size_t get_latest_record_count() const override {
    return 0;
  }
  virtual void set_record_count(size_t frame_idx, size_t record_count,
    bool truncate_if_possible) override { }
  virtual bool set_image_extent(VkExtent3D const& extent) override {
    return false;
  }
  virtual size_t get_buffer_size(size_t frame_idx) const override {
    return 0;
  }
  virtual void *map_memory(size_t frame_idx, size_t record_offset,
    size_t record_count, bool truncate_flag)
    override {
    return nullptr;
  }
  virtual void unmap_memory(size_t frame_idx) override { }
};
typedef std::shared_ptr<vke_resource_none> vke_resource_none_ptr;

#endif
