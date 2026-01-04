#ifndef VKE_RESOURCE_CPU_BUFFER_HPP
#define VKE_RESOURCE_CPU_BUFFER_HPP

#include <vkecpp/vke_resource.hpp>
#include <cstring>

// vke_resource_cpu_bufferは、GPU側のbuffer又はimageへCPUからデータを書き込む
// ことができるようなvke_resource_i型リソース。データを書き込む先のリソースを
// コンストラクタの引数に指定する。コンストラクタの引数に初期値を指定すれば
// その値がGPU側の初期値になる。scoped_map_memoryを使ってmapしたバッファに
// 値を書き込むと、 GPU側のリソースにその値がセットされる。
struct vke_resource_cpu_buffer : public vke_resource_i {
  vke_resource_cpu_buffer(std::string const& name,
    vke_resource_ptr const& gpu_resource,
    std::string const& initial_data = std::string());
  virtual void set_usage_transfer_dst() override {
    m_gpu_resource->set_usage_transfer_dst();
  }
  // レコードのフォーマットを返す。uniformのときは空。
  virtual std::vector<VkFormat> const& get_field_format() const override;
  virtual std::vector<uint32_t> const& get_field_size() const override;
  virtual std::vector<uint32_t> const& get_field_offset() const override;
  virtual std::string get_name() const override;
  virtual bool is_frequently_updated() const override;
  virtual bool is_transient() const override;
  virtual uint32_t get_record_size() const override;
  // レコード数を返す。
  virtual size_t get_record_count(size_t frame_idx) const override;
  // 最後にset_record_count()でセットされたレコード数を返す。
  virtual size_t get_latest_record_count() const override;
  // レコード数をセットする。再割り当てが起きることがある。
  virtual void set_record_count(size_t frame_idx, size_t record_count,
    bool truncate_if_possible) override;
  // imageのサイズをセットする。
  virtual bool set_image_extent(VkExtent3D const& extent) override;
  // バッファの大きさを返す。レコードの大きさとレコード数の積。
  virtual size_t get_buffer_size(size_t frame_idx) const override;
  // ステージングバッファを返す。これはこのクラス固有のメンバ関数。
  vke_buffer_ptr get_stg_buffer(size_t frame_idx) const;
  // GPU側のバッファを返す。imageのときはnullptrを返す。
  virtual vke_buffer_ptr get_gpu_buffer(size_t frame_idx) const override;
  // GPU側のimageを返す。バッファのときはnullptrを返す。
  virtual vke_image_ptr get_gpu_image(size_t frame_idx) const override;
  // GPU側のimage viewを返す。image viewではないリソースのときはnullptrを返す。
  virtual vke_image_view_ptr get_gpu_image_view(size_t frame_idx) const
    override;
  // バッファに変更があった場合、描画コマンドリストにvke_cmd_copy_bufferを
  // 追加し、変更フラグをクリアする。
  virtual void transfer_if_modified(size_t frame_idx,
    vke_command_savelist_add_i& command_savelist) override;
  virtual size_t get_num_in_flight_copies() const override;
  // アロケータを指定してバッファを割り当てる。frames_numはin-flight frame数。
  // uniformについてはrecord_countは1を指定する。このクラスはデバイスやアロ
  // ケータの作成前に作成できるようになっているので、デバイスとアロケータ
  // 作成後にこの関数を呼ぶ必要がある。引数が同じなら複数回呼んでもよい。
  virtual void set_allocator(vke_allocator_ptr const& allocator,
    size_t frames_num, VkExtent2D const& sc_extent) override;
  virtual void write_descriptor_if_modified(vke_update_descriptor_set& upd,
    vke_descriptor_set_ptr const& descset, uint32_t binding,
    VkDescriptorType desctype, VkAccessFlags access, size_t frame_idx)
    override;
  // データを書き込むためにバッファをmapする。データを書き込むことができる
  // のはデバイスが作成されてから。update_freqentlyがtrueのときは
  // 描画フレームごとに毎回書き込まないとダブルバッファリングの効果によって古い
  // データが描画されてしまうので注意。frame_idxは現在の描画対象のframeの
  // インデックス。だたしm_update_frequentlyがfalseのときはこの値は無視される。
  // バッファの大きさがmapする範囲よりより小さいときは再割り当てされる。
  virtual void *map_memory(size_t frame_idx, size_t record_offset,
    size_t record_count, bool truncate_flag) override;
  // mapしたバッファをunmapする。
  virtual void unmap_memory(size_t frame_idx) override;
private:
  std::string const m_name = { };
  vke_resource_ptr const m_gpu_resource;
  // バッファのうちidxでしていされたものだけバッファを割り当てる。
  void allocate_stg_one(size_t frame_idx, size_t record_count);
  // frameのインデックスから、バッファのインデックスを返す。
  size_t get_idx(size_t frame_idx) const;
private:
  vke_allocator_ptr dep_allocator = { };
  struct buffer_and_record_count {
    vke_buffer_allocated_ptr m_buffer;
    size_t m_record_count = 0;
  };
  // 描画フレームごとのバッファ。転送フェーズ前は空でよく、初回転送フェーズの
  // 前に、frames_numに合わせてレンダラによってリサイズされるので、各要素の
  // バッファを割り当てなければならない。頻繁に更新するバッファ(instanceや
  // 一部uniform)ではm_stg_bufferの各要素に別々のバッファを割り当て、更新
  // する際にはそのバッファを上書きする。頻繁に更新しないバッファ(vertexや
  // 一部uniform)ではm_stg_bufferは一つだけ作られ、更新する際にはバッファを
  // 作り直して再びm_stg_bufferにそれがセットされる。
  // m_stg_buffer[]の大きさはm_record_sizeの自然数倍でなくてはならず、とくに
  // uniformのときはm_record_sizeと一致しなければならない。
  std::vector<buffer_and_record_count> m_stg_buffer;
  std::string m_initial_data = { };
  // 転送フェーズでこれがtrueだとm_stg_buffer[frame_idx]からGPUへの転送がキック
  // され、そのあとfalseになる。vke_buffer_infoが複数のレンダラから共有されて
  // いるときはどれかのレンダラからのみ転送がキックされる。
  struct record_range {
    size_t m_record_offset = 0;
    size_t m_record_count = 0;
  };
  std::vector<record_range> m_data_modified = { };
};
typedef std::shared_ptr<vke_resource_cpu_buffer> vke_resource_cpu_buffer_ptr;

#endif
