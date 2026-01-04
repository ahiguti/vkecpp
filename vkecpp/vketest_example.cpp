
#include <vkecpp/vke_compat.hpp>
#include <vkecpp/vke_render_loop.hpp>
#include <vkecpp/vke_renderer_graphics.hpp>
#include <vkecpp/vke_renderer_compute.hpp>
#include <vkecpp/vke_renderer_dear_imgui.hpp>
#include <vkecpp/vke_resource_image_view.hpp>
#include <vkecpp/vke_resource_cpu_buffer.hpp>
#include <vkecpp/vke_resource_buffer.hpp>
#include <vkecpp/vke_resource_offset.hpp>
#include <vkecpp/vke_sdl_event_loop.hpp>
#include <vkecpp/vke_stb_image.hpp>
#include <vkecpp/vketest_example.hpp>
#include <vkecpp/vketest_minibench.hpp>

#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include "tiny_obj_loader.h"

#include <random>
#include <string_view>
#include <chrono>
#include <iomanip>
#include <thread>
#include <atomic>
#include <map>

struct vketest_unif_camera {
  glm::mat4 view_mat = { };
  glm::mat4 proj_mat = { };
  glm::vec4 framecnt = { };
  glm::ivec4 num_instances_3 = { };
};

struct vketest_unif_viewproj {
  glm::mat4 viewproj_mat = { };
};

struct vketest_unif_scene {
  glm::vec4 fore_color = { };
  glm::vec4 back_color = { };
};

struct vketest_inst_data {
  glm::vec4 translation_scale = { };
  glm::quat rotation = { };
  glm::vec4 translation_dt = { };
  glm::quat rotation_dt = { };
};

struct vketest_triangles_vertex {
  glm::vec3 m_position = { };
  glm::vec3 m_normal = { };
  glm::vec3 m_color = { 1.f, 1.f, 1.f, };
  glm::vec2 m_texcoord = { };
};

struct vketest_triangles_mesh {
  std::vector<vketest_triangles_vertex> m_vertices;
  std::vector<uint32_t> m_indices;
};

inline bool
vketest_triangles_mesh_load_from_obj(vketest_triangles_mesh& mesh,
  std::string const& fname, bool indexed = false)
{
  std::string data = vke_load_file(fname);
  tinyobj::ObjReader reader;
  if (!reader.ParseFromString(data, "")) {
    VKE_LOG_ERROR(reader.Error());
    throw std::runtime_error(reader.Error());
  }
  tinyobj::attrib_t const& attr = reader.GetAttrib();
  std::vector<tinyobj::shape_t> const& shapes = reader.GetShapes();
  #if 0
  std::vector<tinyobj::material_t> const& materials = reader.GetMaterials();
  #endif
  // objの位置座標だけでなく法線やテクスチャ座標が違う場合にも別頂点として扱う必要がある。
  auto idx_less = [](tinyobj::index_t const& a, tinyobj::index_t const& b) {
    if (a.vertex_index != b.vertex_index) return a.vertex_index < b.vertex_index;
    if (a.normal_index != b.normal_index) return a.normal_index < b.normal_index;
    return a.texcoord_index < b.texcoord_index;
  };
  std::map<tinyobj::index_t, uint32_t, decltype(idx_less)> unique_map(idx_less);

  for (size_t si = 0; si < shapes.size(); ++si) {
    size_t ofs = 0;
    for (size_t fi = 0; fi < shapes[si].mesh.num_face_vertices.size(); ++fi) {
      for (size_t vi = 0; vi < shapes[si].mesh.num_face_vertices[fi]; ++vi) {
        vketest_triangles_vertex vtx = { };
        tinyobj::index_t const idx = shapes[si].mesh.indices[ofs + vi];
        vtx.m_position.x =   attr.vertices[idx.vertex_index * 3 + 0];
        vtx.m_position.y = - attr.vertices[idx.vertex_index * 3 + 1];
        vtx.m_position.z =   attr.vertices[idx.vertex_index * 3 + 2];
        if (idx.normal_index >= 0) {
          vtx.m_normal.x =   attr.normals[idx.normal_index * 3 + 0];
          vtx.m_normal.y = - attr.normals[idx.normal_index * 3 + 1];
          vtx.m_normal.z =   attr.normals[idx.normal_index * 3 + 2];
        }
        if (idx.texcoord_index >= 0) {
          vtx.m_texcoord.x = attr.texcoords[idx.texcoord_index * 2 + 0];
          vtx.m_texcoord.y = 1.0f - attr.texcoords[idx.texcoord_index * 2 + 1];
        }
        if (!attr.colors.empty()) {
          vtx.m_color.r = attr.colors[idx.vertex_index * 3 + 0];
          vtx.m_color.g = attr.colors[idx.vertex_index * 3 + 1];
          vtx.m_color.b = attr.colors[idx.vertex_index * 3 + 2];
        }
        if (indexed) {
          auto it = unique_map.find(idx);
          if (it != unique_map.end()) {
            mesh.m_indices.push_back(it->second);
          } else {
            uint32_t new_idx = static_cast<uint32_t>(mesh.m_vertices.size());
            mesh.m_vertices.push_back(vtx);
            mesh.m_indices.push_back(new_idx);
            unique_map[idx] = new_idx;
          }
        } else {
          mesh.m_vertices.push_back(std::move(vtx));
        }
      }
      ofs += shapes[si].mesh.num_face_vertices[fi];
    }
  }
  #if 0
  if (indexed) {
    std::reverse(mesh.m_indices.begin(), mesh.m_indices.end());
  } else {
    std::reverse(mesh.m_vertices.begin(), mesh.m_vertices.end());
  }
  #endif
  VKE_LOG_INFO("vertices", mesh.m_vertices.size());
  return true;
}

inline std::pair<std::string, std::string>
vketest_load_mesh(std::string const& filename, vketest_triangles_mesh& mesh,
  bool indexed = false)
{
  vketest_triangles_mesh_load_from_obj(mesh, filename, indexed);
  std::string rvtx, ridx;
  rvtx.resize(mesh.m_vertices.size() * sizeof(vketest_triangles_vertex));
  ridx.resize(mesh.m_indices.size() * sizeof(uint32_t));
  std::memcpy(rvtx.data(), mesh.m_vertices.data(),
    mesh.m_vertices.size() * sizeof(vketest_triangles_vertex));
  std::memcpy(ridx.data(), mesh.m_indices.data(),
    mesh.m_indices.size() * sizeof(uint32_t));
  return std::make_pair(rvtx, ridx);
}

struct vketest_comp_instances {
  // compute shaderでインスタンスデータを更新するレンダラー。
  // インスタンスの個数を変更することができ、そのとき共通部分のインスタンス
  // のデータは引き継がれる。
  struct push_const_s {
    uint32_t m_instance_count = 1024;
    float m_scale = 0.01f;
  };
  std::shared_ptr<vke_pod_value<push_const_s>> m_push_const = { };
  vke_renderer_compute::builder m_b_renderer = { };
  vke_resource_buffer_ptr m_buf_instance = { };
  vke_resource_cpu_buffer_ptr m_buf_instance_cpu = { };
  vketest_comp_instances() {
    m_push_const = std::make_shared<vke_pod_value<push_const_s>>(
      push_const_s());
    m_buf_instance = std::make_shared<vke_resource_buffer>(
      vke_resource_buffer::builder({
        .m_name = "test_compute_buf_instance",
        .m_usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
          | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        .m_record_size = static_cast<uint32_t>(sizeof(vketest_inst_data)),
        //  struct instance_data_s {
        //    vec4 translation_scale;
        //    vec4 rotation;
        //    vec4 translation_dt;
        //    vec4 rotation_dt;
        //  };
        .m_field_format = {
          VK_FORMAT_R32G32B32A32_SFLOAT,
          VK_FORMAT_R32G32B32A32_SFLOAT,
          VK_FORMAT_R32G32B32A32_SFLOAT,
          VK_FORMAT_R32G32B32A32_SFLOAT
        },
        .m_initial_record_count = m_push_const->m_value.m_instance_count,
        .m_frequently_updated = false,
        .m_transient = false,
      }));
    auto const& ninst = m_push_const->m_value.m_instance_count;
    std::string buf_data = gen_record_values(ninst);
    m_buf_instance_cpu = std::make_shared<vke_resource_cpu_buffer>(
      "test_compute_buf_cpu", m_buf_instance, buf_data);
    m_b_renderer = {
      .m_descriptor_bindings = { m_buf_instance_cpu },
      .m_push_constants = { m_push_const },
      .m_shaders = {
        std::make_shared<vke_shader_source>(vke_shader_source({
          .m_filename = "test_comp.comp.glsl",
          .m_shader_kind = shaderc_compute_shader,
        })),
      },
      .m_group_count = std::make_shared<vke_group_count_from_buffer>(
        m_buf_instance, 5u, true),
    };
  }
  static std::string gen_record_values(size_t ninst)
  {
    std::string buf_data(ninst * sizeof(vketest_inst_data), '\0');
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist(-0.99f, 0.99f);
    std::uniform_real_distribution<float> dist_s(-0.005f, 0.005f);
    for (size_t i = 0; i < ninst; ++i) {
      vketest_inst_data inst = {
        .translation_scale = { dist(rng), dist(rng), dist(rng), 0.01f },
        .rotation = glm::quat(1.f, dist(rng), dist(rng), dist(rng)),
        .translation_dt = { dist_s(rng), dist_s(rng), dist_s(rng), 0.f },
        .rotation_dt = glm::quat(1.f, dist_s(rng), dist_s(rng), dist_s(rng)),
      };
      inst.rotation = glm::normalize(inst.rotation);
      inst.rotation_dt = glm::normalize(inst.rotation_dt);
      std::memcpy(&buf_data[i * sizeof(inst)], &inst, sizeof(inst));
    }
    return buf_data;
  }
  void resize_instances(size_t cnt) {
    // インスタンス数をcntに変更する。共通部分のデータは引き継ぐ。
    size_t num_in_flight = m_buf_instance->get_num_in_flight_copies();
      // GPU側bufferの個数を取得する。m_buf_instanceはfrequently_updated_by_cpu
      // がfalseなので1になるはずだが、以下の処理はそうでない場合にも対応でき
      // るようにしておく。
    size_t const prev_count = m_buf_instance->get_latest_record_count();
    if (cnt > prev_count) {
      // インスタンス数を増やすとき
      size_t const add_count = cnt - prev_count;
      std::string const add_data = gen_record_values(cnt);
      size_t const record_size = m_buf_instance->get_record_size();
      std::string_view const add_view(
        add_data.data() + prev_count * record_size,
        add_count * record_size);
      for (size_t fi = 0; fi < num_in_flight; ++fi) {
        vke_resource_i::scoped_map_memory ma(
          *m_buf_instance_cpu, fi, prev_count, add_count, true);
        std::memcpy(ma.get(), add_view.data(), add_view.size());
      }
    } else if (cnt < prev_count) {
      // インスタンス数を減らすとき
      for (size_t fi = 0; fi < num_in_flight; ++fi) {
        m_buf_instance_cpu->set_record_count(fi, cnt, true);
      }
    }
    VKE_LOG_INFO("resize_instances: cnt=", cnt);
    m_push_const->m_value.m_instance_count = static_cast<uint32_t>(cnt);
  }
};

struct vketest_texture {
  // テクスチャをviewport全体に貼り付けるだけの簡単なレンダラー
  std::vector<float> m_mesh = { };
  vke_renderer_graphics::builder m_b_renderer = { };
  vke_resource_image_view_ptr m_iview = { };
  std::vector<vke_renderer_graphics::builder::vertex_and_instance>
    m_vertex_instance = { };
  vketest_texture() {
    // テクスチャを読み込む
    vke_resource_image_view::builder b_iview = {
      .b_sampler = {
        .ci = {
          .magFilter = VK_FILTER_NEAREST,
          .minFilter = VK_FILTER_NEAREST,
          .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        },
      }
    };
    m_iview = std::make_shared<vke_resource_image_view>(
      "color_bars_ivew", b_iview,
      vke_load_image(VKE_ASSET("color_bars_128x128.png")));
    // meshを読み込む
    m_mesh = { -1, -1, -1, 3, 3, -1 };
    std::string mesh_data(6 * sizeof(float), '\0');
    memcpy(&mesh_data[0], m_mesh.data(), m_mesh.size() * sizeof(float));
    // 頂点データ。インスタンスデータ無し。
    m_vertex_instance = {
      {
        .m_vertex = std::make_shared<vke_resource_cpu_buffer>(
          "vertex_buf_cpu",
          std::make_shared<vke_resource_buffer>(vke_resource_buffer::builder({
            .m_name = "vertex_buf",
            .m_usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            .m_record_size = static_cast<uint32_t>(
              vke_format_size(VK_FORMAT_R32G32_SFLOAT)),
            .m_field_format = { VK_FORMAT_R32G32_SFLOAT },
            .m_frequently_updated = false,
            .m_transient = false,
          })),
          mesh_data
        ),
        .m_instance = nullptr,
      },
    };
    auto& b = m_b_renderer;
    b.b_pipeline_graphics.ci_depth_stencil.depthTestEnable = VK_FALSE;
    b.b_pipeline_graphics.ci_depth_stencil.depthWriteEnable = VK_TRUE;
    b.b_pipeline_graphics.ci_depth_stencil.depthCompareOp = VK_COMPARE_OP_NEVER;
    b.m_descriptor_bindings = { m_iview };
    b.m_vertex_instance = m_vertex_instance;
    {
      vke_shader_source src = { };
      src.m_filename = "test_texture.vert.glsl";
      src.m_shader_kind = shaderc_vertex_shader;
      b.m_shaders.push_back(std::make_shared<vke_shader_source>(src));
    }
    {
      vke_shader_source src = { };
      src.m_filename = "test_texture.frag.glsl";
      src.m_shader_kind = shaderc_fragment_shader;
      b.m_shaders.push_back(std::make_shared<vke_shader_source>(src));
    }
  }
};

struct vketest_fb {
  // オフスクリーンレンダリングの描画対象にするためのimageと
  // image viewを保持する構造体。
  vke_resource_image_ptr m_image_comp = { };  // compute filter出力用 color
  vke_resource_image_ptr m_image_color = { }; // graphics filter出力用 color
  vke_resource_image_ptr m_image_depth = { }; // graphics filter出力用 depth
  vke_resource_image_view_ptr m_comp_iview = { };
  vke_resource_image_view_ptr m_color_iview = { };
  vke_resource_image_view_ptr m_depth_iview = { };
  vketest_fb() {
    auto conv_sc_identity = [](VkExtent2D e) -> VkExtent2D { return e; };
      // swapchainの大きさに追従してimageの大きさを変更する。
    {
      // compute filter出力用image (STORAGE_BIT + SAMPLED_BIT)
      vke_image_allocated::builder b = { };
      b.ci_allocation.usage = VMA_MEMORY_USAGE_GPU_ONLY;
      b.ci_image.imageType = VK_IMAGE_TYPE_2D;
      b.ci_image.format = VK_FORMAT_R8G8B8A8_UNORM;
      b.ci_image.extent = { 1280, 720, 1 };
      b.ci_image.usage =
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
      b.m_subresource_range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      m_image_comp = std::make_shared<vke_resource_image>(
        vke_resource_image::builder({
          .m_name = "fb_comp",
          .b_image = b,
          .m_record_size = 4,
          .m_frequently_updated = true,
          .m_transient = true,
          .m_convert_sc_extent = conv_sc_identity,
        })
      );
    }
    {
      // graphics filterの色出力用image (COLOR_ATTACHMENT_BIT + SAMPLED_BIT)
      vke_image_allocated::builder b = { };
      b.ci_allocation.usage = VMA_MEMORY_USAGE_GPU_ONLY;
      b.ci_image.imageType = VK_IMAGE_TYPE_2D;
      b.ci_image.format = VK_FORMAT_R8G8B8A8_UNORM;
      b.ci_image.extent = { 1280, 720, 1 };
      b.ci_image.usage =
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
      b.m_subresource_range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      m_image_color = std::make_shared<vke_resource_image>(
        vke_resource_image::builder({
          .m_name = "fb_color",
          .b_image = b,
          .m_record_size = 4,
          .m_frequently_updated = true,
          .m_transient = true,
          .m_convert_sc_extent = conv_sc_identity,
        })
      );
    }
    {
      // graphicsレンダラーの深度出力用image (DEPTH_STENCIL_ATTACHMENT_BIT)
      vke_image_allocated::builder b = { };
      b.ci_allocation.usage = VMA_MEMORY_USAGE_GPU_ONLY;
      b.ci_image.imageType = VK_IMAGE_TYPE_2D;
      b.ci_image.format = VK_FORMAT_D32_SFLOAT;
      b.ci_image.extent = { 1280, 720, 1 };
      b.ci_image.usage =
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
      b.m_subresource_range.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
      m_image_depth = std::make_shared<vke_resource_image>(
        vke_resource_image::builder({
          .m_name = "fb_depth",
          .b_image = b,
          .m_record_size = 4,
          .m_frequently_updated = true,
          .m_transient = true,
          .m_convert_sc_extent = conv_sc_identity,
        })
      );
    }
    vke_resource_image_view::builder b_iview = { };
    b_iview.b_sampler.ci.magFilter = VK_FILTER_NEAREST;
    b_iview.b_sampler.ci.minFilter = VK_FILTER_NEAREST;
    b_iview.b_sampler.ci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    // compute filter用 color
    b_iview.b_image_view.ci.subresourceRange.aspectMask =
      VK_IMAGE_ASPECT_COLOR_BIT;
    m_comp_iview = std::make_shared<vke_resource_image_view>(
      "fb_comp_iv", b_iview, m_image_comp);
    // graphics filter用 color
    b_iview.b_image_view.ci.subresourceRange.aspectMask =
      VK_IMAGE_ASPECT_COLOR_BIT;
    m_color_iview = std::make_shared<vke_resource_image_view>(
      "fb_color_iv", b_iview, m_image_color);
    // graphics filter用 depth
    b_iview.b_image_view.ci.subresourceRange.aspectMask =
      VK_IMAGE_ASPECT_DEPTH_BIT;
    m_depth_iview = std::make_shared<vke_resource_image_view>(
      "fb_depth_iv", b_iview, m_image_depth);
  }
};

struct vke_group_count_from_image
  : public vke_renderer_compute::group_count_i
{
  // imageの大きさからvketest_filter_compのグループ数を計算する
  // 関数オブジェクト。
  vke_resource_ptr m_resource = { };
  uint32_t m_block_size_x = 0;
  uint32_t m_block_size_y = 0;
  vke_group_count_from_image(vke_resource_ptr const& resource,
    uint32_t bx, uint32_t by)
    : m_resource(resource), m_block_size_x(bx), m_block_size_y(by) { }
  std::array<uint32_t, 3> get_group_count() const noexcept override {
    auto img = m_resource->get_gpu_image(0);
    if (!img) { return { 1, 1, 1 }; }
    auto ext = img->get_extent();
    return {
      (ext.width + m_block_size_x - 1) / m_block_size_x,
      (ext.height + m_block_size_y - 1) / m_block_size_y,
      1
    };
  }
};

struct vketest_filter_comp {
  // imageからimageへフィルタリング処理を行うレンダラー。
  // computeパイプラインを使う。
  struct push_const_s {
    int m_iter_max = 1024;
  };
  std::shared_ptr<vke_pod_value<push_const_s>> m_push_const = { };
  vke_renderer_compute::builder m_b_renderer = { };
  vketest_filter_comp(vke_resource_image_view_ptr const& src_view,
    vke_resource_image_view_ptr const& dst_view)
  {
    m_push_const = std::make_shared<vke_pod_value<push_const_s>>(push_const_s());
    m_b_renderer = {
      .m_descriptor_bindings = { src_view, dst_view },
      .m_push_constants = { m_push_const },
      .m_shaders = {
        std::make_shared<vke_shader_source>(vke_shader_source({
          .m_filename = "heavy_comp.comp.glsl",
          .m_shader_kind = shaderc_compute_shader,
        })),
      },
      .m_group_count = std::make_shared<vke_group_count_from_image>(
        dst_view, 8, 8),
    };
  }
};

struct vketest_filter_graphics {
  // imageからimageへ単純なフィルタリング処理を行うレンダラー。
  // graphicsパイプラインを使う。
  std::vector<float> m_mesh = { };
  vke_renderer_graphics::builder m_b_renderer = { };
  std::vector<vke_renderer_graphics::builder::vertex_and_instance>
    m_vertex_instance = { };
  vketest_filter_graphics(vke_resource_image_view_ptr const& src_color_iview) {
    m_mesh = { -1, -1, -1, 3, 3, -1 };
    std::string mesh_data(6 * sizeof(float), '\0');
    memcpy(&mesh_data[0], m_mesh.data(), m_mesh.size() * sizeof(float));
    m_vertex_instance = {
      {
        .m_vertex = std::make_shared<vke_resource_cpu_buffer>(
          "inst_filter_cpu",
          std::make_shared<vke_resource_buffer>(vke_resource_buffer::builder({
            .m_name = "inst_filter",
            .m_usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            .m_record_size = static_cast<uint32_t>(
              vke_format_size(VK_FORMAT_R32G32_SFLOAT)),
            .m_field_format = { VK_FORMAT_R32G32_SFLOAT },
            .m_frequently_updated = false,
            .m_transient = false,
          })),
          mesh_data
        ),
        .m_instance = nullptr,
      },
    };
    auto& b = m_b_renderer;
    b.b_pipeline_graphics.ci_depth_stencil.depthTestEnable = VK_FALSE;
    b.b_pipeline_graphics.ci_depth_stencil.depthWriteEnable = VK_FALSE;
    b.b_pipeline_graphics.ci_depth_stencil.depthCompareOp = VK_COMPARE_OP_NEVER;
    b.m_descriptor_bindings = { src_color_iview };
    b.m_vertex_instance = m_vertex_instance;
    {
      vke_shader_source src = { };
      src.m_filename = "test_filter.vert.glsl";
      src.m_shader_kind = shaderc_vertex_shader;
      b.m_shaders.push_back(std::make_shared<vke_shader_source>(src));
    }
    {
      vke_shader_source src = { };
      src.m_filename = "test_filter.frag.glsl";
      src.m_shader_kind = shaderc_fragment_shader;
      b.m_shaders.push_back(std::make_shared<vke_shader_source>(src));
    }
  }
};

struct vketest_imgui {
  vke_renderer_dear_imgui::builder m_b_renderer = { };
  vke_renderer_dear_imgui_ptr m_renderer =
    std::make_shared<vke_renderer_dear_imgui>(m_b_renderer);
};

struct vketest_mesh {
  std::vector<vketest_triangles_mesh> m_mesh = { };
  vke_renderer_graphics::builder m_b_renderer = { };
  uint64_t m_drawer_frame_count = 0;
  std::shared_ptr<vke_pod_value<vketest_unif_viewproj>> m_unif_viewproj = { };
  vke_resource_cpu_buffer_ptr m_unif_camera = { };
  vke_resource_cpu_buffer_ptr m_unif_scene = { };
  vke_resource_image_view_ptr m_iview = { };
  // 頂点データとインスタンスデータ。
  std::vector<vke_renderer_graphics::builder::vertex_and_instance>
    m_vertex_instance = { };
  uint32_t num_instances_x = 2;
  float m_instance_scale = 0.03f;
  vketest_mesh(vke_resource_ptr const& buf_comp_instance) {
    // テクスチャを読み込む
    m_iview = std::make_shared<vke_resource_image_view>(
      "color_bar_iv", vke_resource_image_view::builder(),
      vke_load_image(VKE_ASSET("spot/spot_texture.png")));
    // viewproj行列。push constantとして渡す。
    m_unif_viewproj = std::make_shared<vke_pod_value<vketest_unif_viewproj>>();
    // カメラ。uniform bufferとして渡す
    m_unif_camera = std::make_shared<vke_resource_cpu_buffer>(
      "unif_cam_cpu",
      std::make_shared<vke_resource_buffer>(vke_resource_buffer::builder({
        .m_name = "unif_cam",
        .m_usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .m_record_size = static_cast<uint32_t>(sizeof(vketest_unif_camera)),
        .m_initial_record_count = 1,
        .m_frequently_updated = true,
        .m_transient = true,
      })));
    // シーン共通データ。uniform bufferとして渡す
    m_unif_scene = std::make_shared<vke_resource_cpu_buffer>(
      "unif_scene_cpu",
      std::make_shared<vke_resource_buffer>(vke_resource_buffer::builder({
        .m_name = "unif_scene",
        .m_usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .m_record_size = static_cast<uint32_t>(sizeof(vketest_unif_scene)),
        .m_initial_record_count = 1,
        .m_frequently_updated = true,
        .m_transient = true
      })));
    // meshを読み込む
    m_mesh.resize(3);
    std::pair<std::string, std::string> mesh_data[3];
    mesh_data[0] = vketest_load_mesh(VKE_ASSET("spot/spot_triangulated.obj"), m_mesh[0],
      true);
    mesh_data[1] = vketest_load_mesh(VKE_ASSET("cube.obj"), m_mesh[1], true);
    mesh_data[2] = vketest_load_mesh(VKE_ASSET("ico_sphere.obj"), m_mesh[2],
      true);
    // 頂点データとインスタンスデータ。オブジェクトの種類はobj2とcube
    // の2つ用意。
    for (size_t i = 0; i < 2; ++i) {
      m_vertex_instance.push_back({
        .m_index = std::make_shared<vke_resource_cpu_buffer>(
          "index_obj2_cpu",
          std::make_shared<vke_resource_buffer>(
            vke_resource_buffer::builder({
              .m_name = "index_obj2",
              .m_usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
              .m_record_size = static_cast<uint32_t>(sizeof(uint32_t)),
              .m_field_format = { VK_FORMAT_R32_UINT },
              .m_initial_record_count = 0,
              .m_frequently_updated = false,
              .m_transient = false,
            })
          ),
          mesh_data[i].second
        ),
        .m_vertex = std::make_shared<vke_resource_cpu_buffer>(
          "vertex_obj2_cpu",
          std::make_shared<vke_resource_buffer>(
            vke_resource_buffer::builder({
              .m_name = "vertex_obj2",
              .m_usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
              .m_record_size = static_cast<uint32_t>(
                sizeof(vketest_triangles_vertex)),
              .m_field_format = {
                VK_FORMAT_R32G32B32_SFLOAT,
                VK_FORMAT_R32G32B32_SFLOAT,
                VK_FORMAT_R32G32B32_SFLOAT,
                VK_FORMAT_R32G32_SFLOAT
              },
              .m_initial_record_count = 0,
              .m_frequently_updated = false,
              .m_transient = false,
            })
          ),
          mesh_data[i].first
        ),
        .m_instance = std::make_shared<vke_resource_cpu_buffer>(
          "inst_obj2_cpu",
          std::make_shared<vke_resource_buffer>(
            vke_resource_buffer::builder({
              .m_name = "inst_obj2",
              .m_usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
              .m_record_size = static_cast<uint32_t>(sizeof(vketest_inst_data)),
              .m_field_format = {
                VK_FORMAT_R32G32B32A32_SFLOAT,
                VK_FORMAT_R32G32B32A32_SFLOAT,
                VK_FORMAT_R32G32B32A32_SFLOAT,
                VK_FORMAT_R32G32B32A32_SFLOAT
              },
              .m_initial_record_count = 0,
              .m_frequently_updated = true,
              .m_transient = true,
            })
          )
        ),
      });
    }
    // computeでinstanceデータを生成
    {
      m_vertex_instance.push_back({
        .m_index = std::make_shared<vke_resource_cpu_buffer>(
          "index_compinst_cpu",
          std::make_shared<vke_resource_buffer>(
            vke_resource_buffer::builder({
              .m_name = "index_compinst",
              .m_usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
              .m_record_size = static_cast<uint32_t>(sizeof(uint32_t)),
              .m_field_format = { VK_FORMAT_R32_UINT },
              .m_initial_record_count = 0,
              .m_frequently_updated = false,
              .m_transient = false,
            })
          ),
          mesh_data[2].second
        ),
        .m_vertex = std::make_shared<vke_resource_cpu_buffer>(
          "vertex_compinst_cpu",
          std::make_shared<vke_resource_buffer>(
            vke_resource_buffer::builder({
              .m_name = "vertex_compinst",
              .m_usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
              .m_record_size = static_cast<uint32_t>(
                sizeof(vketest_triangles_vertex)),
              .m_field_format = {
                VK_FORMAT_R32G32B32_SFLOAT,
                VK_FORMAT_R32G32B32_SFLOAT,
                VK_FORMAT_R32G32B32_SFLOAT,
                VK_FORMAT_R32G32_SFLOAT
              },
              .m_initial_record_count = 0,
              .m_frequently_updated = false,
              .m_transient = false,
            })
          ),
          mesh_data[2].first
        ),
        .m_instance = buf_comp_instance
      });
    }
    auto& b = m_b_renderer;
    b.b_pipeline_graphics.ci_depth_stencil.depthTestEnable = VK_TRUE;
    b.b_pipeline_graphics.ci_depth_stencil.depthWriteEnable = VK_TRUE;
    b.b_pipeline_graphics.ci_depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS;
    b.m_descriptor_bindings = { m_unif_camera, m_unif_scene, m_iview };
    b.m_push_constants = { m_unif_viewproj };
    b.m_vertex_instance = m_vertex_instance;
    {
      vke_shader_source src = { };
      src.m_filename = "test_tri2.vert.glsl";
      src.m_shader_kind = shaderc_vertex_shader;
      b.m_shaders.push_back(std::make_shared<vke_shader_source>(src));
    }
    {
      vke_shader_source src = { };
      src.m_filename = "test_tri2.frag.glsl";
      src.m_shader_kind = shaderc_fragment_shader;
      b.m_shaders.push_back(std::make_shared<vke_shader_source>(src));
    }
  }
  #if 0
  void next_data(int button) {
    if (button == 0) {
      num_instances_x += 2;
    } else {
      if (num_instances_x > 2) {
        num_instances_x -= 2;
      }
    }
    VKE_LOG_INFO("num_instances_x", num_instances_x);
  }
  #endif
  void update_data(size_t frame_idx, int width, int height) {
    // unif_cameraに値を詰め込む
    {
      glm::vec3 camera_pos0 = { 0.f, 0.f, -2.f };
        // uniformにviewとprojをセットするときのcamera位置
      glm::vec3 camera_pos1 = { 0.f, 0.f, -1.5f };
        // push constant にviewprojをセットするときのcamera位置
      glm::mat4 view0 = glm::translate(glm::mat4(1.f), camera_pos0);
      glm::mat4 view1 = glm::translate(glm::mat4(1.f), camera_pos1);
      float aspect = 1700.f / 900.f;
      if (height > 0) {
        aspect = static_cast<float>(width) / static_cast<float>(height);
      }
      glm::mat4 proj = glm::perspective(glm::radians(70.f),
        aspect, 0.1f, 200.f);
      vketest_unif_camera c = {
        .view_mat = view0,
        .proj_mat = proj,
        .framecnt = { static_cast<float>(m_drawer_frame_count % 1000) * 1.0f,
          0.f, 0.f, 0.f },
        .num_instances_3 = { num_instances_x, num_instances_x,
          num_instances_x, 0 }
      };
      {
        vke_resource_i::scoped_map_memory ma(
          *m_unif_camera, frame_idx, 0, 1, true);
        std::memcpy(ma.get(), &c, sizeof(c));
      }
      // push constantのテスト。viewprojをpush constantで渡す。
      m_unif_viewproj->m_value.viewproj_mat = proj * view1;
    }
    // unif_sceneに値を詰め込む
    {
      float const c = static_cast<float>(m_drawer_frame_count % 100) * .01f;
      vketest_unif_scene s = {
        .fore_color = { 0.5, 0.1, 0.8, 1.0 },
        .back_color = { 0.1, 0.5, 0.1, 1.0 }
      };
      s.fore_color.r = (c < 0.5f ? c : (1.0f - c)) * 2.0f;
      vke_resource_i::scoped_map_memory ma(
        *m_unif_scene, frame_idx, 0, 1, true);
      std::memcpy(ma.get(), &s, sizeof(s));
    }
    // inst_dataに値を詰め込む。左半分にobj2、右半分にcubeを表示。
    auto const num_instances_y = num_instances_x;
    auto const num_instances_z = num_instances_x;
    auto const num_instances =
      num_instances_x * num_instances_y * num_instances_z;
    {
      vke_resource_i::scoped_map_memory mm(
        *m_vertex_instance[0].m_instance, frame_idx, 0,
        num_instances / 2, true);
      char *const p = static_cast<char *>(mm.get());
      // xの値は前半だけ
      for (size_t ix = 0; ix < num_instances_x / 2; ++ix) {
        for (size_t iy = 0; iy < num_instances_y; ++iy) {
          for (size_t iz = 0; iz < num_instances_z; ++iz) {
            size_t const ixyz =
              ((ix * num_instances_y) + iy) * num_instances_x + iz;
            float ixf = static_cast<float>(ix)
              / static_cast<float>(num_instances_x - 1);
            float iyf = static_cast<float>(iy)
              / static_cast<float>(num_instances_y - 1);
            float izf = static_cast<float>(iz)
              / static_cast<float>(num_instances_z - 1);
            glm::mat4 rot = glm::rotate(
              glm::mat4(1.f),
              glm::radians(
                static_cast<float>(m_drawer_frame_count + ixyz * 1)
                * 1.0f),
              glm::vec3(0, 1, 0));
            #if 0
            glm::mat4 sca = glm::scale(glm::vec3(0.03, 0.03, 0.03));
            glm::mat4 rot_sca = rot * sca;
            glm::mat4 tr = glm::translate(glm::vec3(
              ixf * 2.0 - 1.0, iyf * 2.0 - 1.0, izf * 2.0 - 1.0));
            glm::mat4 tr_rot_sca = tr * rot_sca;
            vketest_inst_data d = {
              .model_mat = tr_rot_sca
            };
            #endif
            vketest_inst_data d = {
              .translation_scale = glm::vec4(
                ixf * 2.0 - 1.0, iyf * 2.0 - 1.0, izf * 2.0 - 1.0,
                m_instance_scale),
              .rotation = glm::quat_cast(rot),
            };
            std::memcpy(p + ixyz * sizeof(vketest_inst_data), &d,
              sizeof(vketest_inst_data));
          }
        }
      }
    }
    {
      vke_resource_i::scoped_map_memory mm(
        *m_vertex_instance[1].m_instance, frame_idx, 0,
        num_instances / 2, true);
      char *const p = static_cast<char *>(mm.get());
      // xの値は後半だけ
      for (size_t ix = 0; ix < num_instances_x / 2; ++ix) {
        for (size_t iy = 0; iy < num_instances_y; ++iy) {
          for (size_t iz = 0; iz < num_instances_z; ++iz) {
            size_t const ixyz =
              ((ix * num_instances_y) + iy) * num_instances_x + iz;
            float ixf = static_cast<float>(ix + num_instances_x / 2)
              / static_cast<float>(num_instances_x - 1);
            float iyf = static_cast<float>(iy)
              / static_cast<float>(num_instances_y - 1);
            float izf = static_cast<float>(iz)
              / static_cast<float>(num_instances_z - 1);
            glm::mat4 rot = glm::rotate(
              glm::mat4(1.f),
              glm::radians(
                static_cast<float>(m_drawer_frame_count + ixyz * 1)
                * 1.0f),
              glm::vec3(0, 1, 0));
            #if 0
            glm::mat4 sca = glm::scale(glm::vec3(0.03, 0.03, 0.03));
            glm::mat4 rot_sca = rot * sca;
            glm::mat4 tr = glm::translate(glm::vec3(
              ixf * 2.0 - 1.0, iyf * 2.0 - 1.0, izf * 2.0 - 1.0));
            glm::mat4 tr_rot_sca = tr * rot_sca;
            vketest_inst_data d = {
              .model_mat = tr_rot_sca
            };
            #endif
            vketest_inst_data d = {
              .translation_scale = glm::vec4(
                ixf * 2.0 - 1.0, iyf * 2.0 - 1.0, izf * 2.0 - 1.0,
                m_instance_scale),
              .rotation = glm::quat_cast(rot),
            };
            std::memcpy(p + ixyz * sizeof(vketest_inst_data), &d,
              sizeof(vketest_inst_data));
          }
        }
      }
    }
    ++m_drawer_frame_count;
  }
};

struct vketest_fps_counter {
  double m_fps_display = 0.0;
  uint64_t m_fps_frame_counter = 0;
  std::chrono::steady_clock::time_point m_fps_last_update = { };
  bool m_fps_initialized = false;
};

struct vketest_state {
  int m_present_mode = 1;
  int m_num_objects = 1024;
  std::vector<float> m_gpu_frame_times = std::vector<float>(128);
  size_t m_gpu_frame_times_idx = 0;
  std::vector<float> m_cpu_frame_times = std::vector<float>(128);
  size_t m_cpu_frame_times_idx = 0;
};

struct vketest_example {
  vketest_example(std::vector<std::string> const& args) {
    {
      for (size_t i = 1; i < args.size(); ++i) {
        std::string const vulkan_phy = "vulkan_phy=";
        auto const& arg = args[i];
        if (arg.substr(0, vulkan_phy.size()) == vulkan_phy) {
          // 使用するデバイスを指定する。デバイス名がこの文字列をprefixとして
          // 持つものだけが選択されるようになる。
          m_device_name = arg.substr(vulkan_phy.size());
          VKE_LOG_INFO("vulkan_phy: ", m_device_name);
        }
      }
    }
  #ifdef DEBUG
    vke_set_log_priority(1);
    VKE_LOG_INFO("debug build");
  #else
    vke_set_log_priority(4);
    VKE_LOG_INFO("nodebug build");
  #endif
    m_mesh = std::make_unique<vketest_mesh>(m_compute.m_buf_instance);
    m_filter_comp = std::make_unique<vketest_filter_comp>(
      m_fb.m_color_iview, m_fb.m_comp_iview);
    m_filter_graphics = std::make_unique<vketest_filter_graphics>(m_fb.m_comp_iview);
    m_color_att_ptr = std::make_shared<VkRenderingAttachmentInfo>(
      VkRenderingAttachmentInfo{
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
    });
    vke_render_loop::builder b_render_loop = {
      .b_device = { .m_device_name = m_device_name },
      .m_swapchain_depth_format = VK_FORMAT_UNDEFINED,
      .m_renderings = {
        {
          .m_renderers = {
            std::make_shared<vke_renderer_compute>(
              "p_compute", m_compute.m_b_renderer),
          },
        },
        {
          .m_color_attachments =
            { { m_fb.m_color_iview, m_color_att_ptr } },
          .m_depth_attachment = { m_fb.m_depth_iview, nullptr },
          .m_renderers = {
            std::make_shared<vke_renderer_graphics>(
              "p_texture", m_texture.m_b_renderer),
            std::make_shared<vke_renderer_graphics>(
              "p_testdata", m_mesh->m_b_renderer),
          }
        },
        {
          .m_renderers = {
            std::make_shared<vke_renderer_compute>(
              "p_filter_comp", m_filter_comp->m_b_renderer),
          },
        },
        {
          .m_color_attachments = { { nullptr, nullptr } },
          .m_depth_attachment = { nullptr, nullptr },
          .m_renderers = {
            std::make_shared<vke_renderer_graphics>(
              "p_copy", m_filter_graphics->m_b_renderer),
            m_imgui.m_renderer,
          }
        },
      }
    };
    m_b_swapchain = b_render_loop.b_swapchain;
    vke_sdl_event_loop::builder b_sdl = { };
    b_sdl.b_render_loop = std::move(b_render_loop);
    m_sdl_main = std::make_unique<vke_sdl_event_loop>(b_sdl);
  }
  bool draw_frame() {
    bool trigger_resize = false;

    // FPS is updated once per second (displayed in ImGui window).
    {
      using clock = std::chrono::steady_clock;
      auto const now = clock::now();
      if (!m_fps_counter.m_fps_initialized) {
        m_fps_counter.m_fps_initialized = true;
        m_fps_counter.m_fps_last_update = now;
        m_fps_counter.m_fps_frame_counter = 0;
        m_fps_counter.m_fps_display = 0.0;
      }
      ++m_fps_counter.m_fps_frame_counter;
      auto const elapsed = now - m_fps_counter.m_fps_last_update;
      if (elapsed >= std::chrono::seconds(1)) {
        double const seconds = std::chrono::duration<double>(elapsed).count();
        if (seconds > 0.0) {
          m_fps_counter.m_fps_display =
            static_cast<double>(m_fps_counter.m_fps_frame_counter) / seconds;
        }
        m_fps_counter.m_fps_frame_counter = 0;
        m_fps_counter.m_fps_last_update = now;
      }
    }

    SDL_Event ev = { };
    while (m_sdl_main->poll_event(ev)) {
      auto const imgui = m_imgui.m_renderer->get_dear_imgui();
      if (imgui != nullptr) {
        imgui->process_event(ev);
      }
      if (ev.type == SDL_EVENT_QUIT) {
        m_quit = true;
        break;
      }
      if (ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) {
        if (ev.key.scancode == SDL_SCANCODE_LSHIFT) {
          m_lagtest_keydown = (ev.type == SDL_EVENT_KEY_DOWN);
        } else if (ev.key.scancode == SDL_SCANCODE_W ||
          ev.key.scancode == SDL_SCANCODE_E) {
          int w = 0;
          int h = 0;
          if (SDL_GetWindowSize(m_sdl_main->get_sdl_window()->get(), &w, &h)) {
            if (ev.key.scancode == SDL_SCANCODE_W) {
              if (w > 100) {
                --w;
                --h;
              }
            } else {
              ++w;
              ++h;
            }
            SDL_SetWindowSize(m_sdl_main->get_sdl_window()->get(), w, h);
          }
        }
      #if 0
      } else if (ev.type == SDL_EVENT_FINGER_DOWN) {
        m_finger_down.insert(ev.tfinger.fingerID);
      } else if (ev.type == SDL_EVENT_FINGER_UP) {
        VKE_LOG_INFO("finger up", ev.tfinger.x, ev.tfinger.y);
        if (m_finger_down.size() > 0) {
          int btn = m_finger_down.size() > 1 ? 0 : 1;
          m_mesh->next_data(btn);
          m_finger_down.clear();
        }
      } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        #if !defined(VKE_TARGET_IOS) && !defined(VKE_TARGET_ANDROID)
        int btn = (ev.button.button != 1) ? 0 : 1;
        m_mesh->next_data(btn);
        #endif
      #endif
      }
    }
    if (m_quit) {
      return true;
    }
    auto render_loop = m_sdl_main->get_render_loop();
    if (render_loop == nullptr) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
      return false;
    }
    {
      auto imgui = m_imgui.m_renderer->get_dear_imgui();
      if (imgui != nullptr) {
        imgui->begin_frame();
        auto const fontsz = ImGui::GetFontSize();
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(fontsz * 30, fontsz * 30),
          ImGuiCond_FirstUseEver);
        ImGui::Begin("Vulkan Test", nullptr);
        ImGui::Text("FPS: %.1f",
          static_cast<float>(m_fps_counter.m_fps_display));
        ImGui::Separator();
        auto const vsm = m_state.m_present_mode == 0 ? "FIFO"
          : m_state.m_present_mode == 1 ? "IMMEDIATE"
          : "MAILBOX";
        if (ImGui::Button(vsm)) {
          m_state.m_present_mode = (m_state.m_present_mode + 1) % 3;
          m_b_swapchain->m_present_mode =
            m_state.m_present_mode == 0 ? VK_PRESENT_MODE_FIFO_KHR
            : m_state.m_present_mode == 1 ? VK_PRESENT_MODE_IMMEDIATE_KHR
            : VK_PRESENT_MODE_MAILBOX_KHR;
          trigger_resize = true;
        }
        {
          size_t cnt = m_compute.m_buf_instance->get_record_count(
            render_loop->get_drawing_frame_index());
          size_t mx = 1;
          while (mx <= cnt) { mx <<= 1u; }
          size_t mi = mx / 2;
          mx -= 1;
          int val = static_cast<int>(cnt);
          ImGui::SliderInt("Obj1", &val, static_cast<int>(mi),
            static_cast<int>(mx));
          if (val != static_cast<int>(cnt)) {
            m_compute.resize_instances(static_cast<size_t>(val));
          }
        }
        ImGui::SameLine();
        if (ImGui::Button(" *2 ")) {
          size_t cnt = m_compute.m_buf_instance->get_record_count(
            render_loop->get_drawing_frame_index());
          cnt = (cnt == 0) ? 1 : cnt * 2;
          m_compute.resize_instances(cnt);
        }
        ImGui::SameLine();
        if (ImGui::Button(" /2 ")) {
          size_t cnt = m_compute.m_buf_instance->get_record_count(
            render_loop->get_drawing_frame_index());
          cnt /= 2;
          m_compute.resize_instances(cnt);
        }
        {
          float& val = m_compute.m_push_const->m_value.m_scale;
          ImGui::SliderFloat("Obj1 Scale", &val, 0.0f, 0.1f);
        }
        {
          int val = static_cast<int>(m_mesh->num_instances_x) / 2;
          ImGui::SliderInt("Obj2", &val, 0, 16);
          m_mesh->num_instances_x = static_cast<uint32_t>(val) * 2;
        }
        {
          float& val = m_mesh->m_instance_scale;
          ImGui::SliderFloat("Obj2 Scale", &val, 0.0f, 1.0f);
        }
        {
          int& val = m_filter_comp->m_push_const->m_value.m_iter_max;
          int exponent = 0;
          int temp = val;
          while (temp > 1) {
            temp >>= 1;
            exponent++;
          }
          if (ImGui::SliderInt("Iter Max", &exponent, 0, 20)) {
            val = 1 << exponent;
          }
          ImGui::SameLine();
          ImGui::Text("= %d", val);
        }
        ImGui::Separator();
        if (m_bench_running) {
          ImGui::Text("Benchmarking...");
        } else {
          if (ImGui::Button("Run Minibench")) {
            m_bench_running = true;
            std::thread([this]() {
              m_bench_result = vketest_minibench();
              m_bench_running = false;
            }).detach();
          }
        }
        {
          double const v = m_bench_result.load();
          char buf[64];
          snprintf(buf, sizeof(buf), "%.3f", v);
          std::string s(buf);
          size_t pos = s.find('.');
          if (pos == std::string::npos) { pos = s.size(); }
          int ipos = static_cast<int>(pos);
          while ((ipos -= 3) > (s[0] == '-' ? 1 : 0)) {
            s.insert(ipos, ",");
          }
          ImGui::Text("Result: %s", s.c_str());
        }
        {
          ImVec2 pos = ImGui::GetCursorScreenPos();
          auto ft_gpu = render_loop->get_frame_gpu_time_ns() * 0.001f;
          m_state.m_gpu_frame_times[m_state.m_gpu_frame_times_idx]
            = static_cast<float>(ft_gpu);
          m_state.m_gpu_frame_times_idx = (m_state.m_gpu_frame_times_idx + 1)
            % m_state.m_gpu_frame_times.size();
          ImGui::PushStyleColor(ImGuiCol_PlotLines,
            IM_COL32(255, 255, 0, 255));
          ImGui::PlotLines("##GPU Frame Time",
            m_state.m_gpu_frame_times.data(),
            static_cast<int>(m_state.m_gpu_frame_times.size()),
            static_cast<int>(m_state.m_gpu_frame_times_idx),
            nullptr,
            0., 50000., ImVec2(0, 200));
          ImGui::PopStyleColor();
          ImGui::SetCursorScreenPos(pos);
          ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
          ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(0, 0, 0, 0));
          ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(0, 0, 0, 0));
          auto ft_cpu = render_loop->get_frame_cpu_time_ns() * 0.001f;
          m_state.m_cpu_frame_times[m_state.m_cpu_frame_times_idx]
            = static_cast<float>(ft_cpu);
          m_state.m_cpu_frame_times_idx = (m_state.m_cpu_frame_times_idx + 1)
            % m_state.m_cpu_frame_times.size();
          ImGui::PushStyleColor(ImGuiCol_PlotLines,
            IM_COL32(255, 255, 255, 255));
          ImGui::PlotLines("##CPU Frame Time",
            m_state.m_cpu_frame_times.data(),
            static_cast<int>(m_state.m_cpu_frame_times.size()),
            static_cast<int>(m_state.m_cpu_frame_times_idx),
            vke_concat(std::fixed, std::setprecision(3),
              "cpu:", ft_cpu, "gpu:", ft_gpu, "us").c_str(),
            0., 50000., ImVec2(0, 200));
          ImGui::PopStyleColor();
          ImGui::PopStyleColor(3);
        }
        ImGui::End();
        ImGui::ShowDemoWindow();
        imgui->end_frame();
      }
    }
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(m_sdl_main->get_sdl_window()->get(), &w, &h);
    m_mesh->update_data(render_loop->get_drawing_frame_index(), w, h);
    {
      float const color_v = m_lagtest_keydown ? 1.0f : 0.0f;
      auto& ca = *m_color_att_ptr;
      // メモ: 動的レンダリングではなくrender passを使う場合はここでloadOpなどを
      // 指定しても反映されない？
      // ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
      // ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
      ca.clearValue.color = { .float32 = { color_v, color_v, color_v, 1.0f } };
    }
    m_sdl_main->draw();
    if (trigger_resize) {
      render_loop->resized();
    }
    return false;
  }
  std::atomic<double> m_bench_result = { 0.0 };
  std::atomic<bool> m_bench_running = { false };
  std::string m_device_name;
  vketest_state m_state;
  vketest_fps_counter m_fps_counter;
  bool m_lagtest_keydown = false;
  bool m_quit = false;
  std::set<SDL_FingerID> m_finger_down;
  std::shared_ptr<VkRenderingAttachmentInfo> m_color_att_ptr;
  std::shared_ptr<vke_swapchain::builder> m_b_swapchain;
  vketest_comp_instances m_compute;
  vketest_texture m_texture;
  vketest_fb m_fb;
  vketest_imgui m_imgui;
  std::unique_ptr<vketest_mesh> m_mesh;
  std::unique_ptr<vketest_filter_comp> m_filter_comp;
  std::unique_ptr<vketest_filter_graphics> m_filter_graphics;
  std::unique_ptr<vke_sdl_event_loop> m_sdl_main;
};

#ifdef VKE_TARGET_IOS
static void vketest_animation_callback(void *data)
{
  vketest_example *ctx = static_cast<vketest_example *>(data);
  try {
    if (ctx->draw_frame()) {
      SDL_Log("Quit");
      exit(0);
    }
  } catch (std::exception const& ex) {
    SDL_Log("Caught c++ exception: %s", ex.what());
    exit(1);
  } catch (...) {
    SDL_Log("Caught unknown exception");
    exit(1);
  }
}
#endif

#ifdef VKE_TARGET_IOS
static bool
handle_app_events(void *userdata, SDL_Event *event)
{
  switch (event->type) {
  case SDL_EVENT_TERMINATING:
  case SDL_EVENT_LOW_MEMORY:
  case SDL_EVENT_WILL_ENTER_BACKGROUND:
  case SDL_EVENT_DID_ENTER_BACKGROUND:
  case SDL_EVENT_WILL_ENTER_FOREGROUND:
  case SDL_EVENT_DID_ENTER_FOREGROUND:
    return false;
  defult:
    break;
  }
  return true;
}
#endif

int vketest_example_main(std::vector<std::string> const& args)
{
  #ifdef VKE_TARGET_IOS
    // iOSのときAnimationCallbackを使う。使わなくても動くが30fpsに
    // 固定しにくい。
    // SDL_SetEventFilter(handle_app_events, nullptr); // 必要なのか？
    vketest_example *ctx = new vketest_example(args);
    SDL_Window *sdlw = ctx->m_sdl_main->get_sdl_window()->get();
    // 60fpsにすると、一度60fpsに間に合わなくなるとそれ以降フレームレートが
    // 不安定になり60fpsに復旧できなくなる問題がある。30fpsにするとその問題は
    // 起きないが描画自体は安定しない。
    // -> iOS更新で解消された可能性あり。
    if (!SDL_SetiOSAnimationCallback(sdlw, 1, vketest_animation_callback,
      ctx)) {
      SDL_Log("SDL_SetiOSAnimationCallback: %s", SDL_GetError());
      return 1;
    }
    // SDL_SetiOSEventPump(false); // 必要なのか？
    return 0;
  #else
    try {
      vketest_example ctx(args);
      while (!ctx.draw_frame()) {
      }
      return 0;
    } catch (std::exception const& ex) {
      SDL_Log("Caught c++ exception: %s", ex.what());
    } catch (...) {
      SDL_Log("Caught unknown exception");
    }
    return 1;
  #endif
}
