#include <vkecpp/vke_stb_image.hpp>

int vke_stb_init = [] {
  stbi_convert_iphone_png_to_rgb(1);
    // グローバル変数を書き換えるのでプロセス全体に影響する。
    // 別の箇所で0にセットしていると初期化順序により不定になるので注意。
    // これをセットしないとiPhoneのアセットにセットしたPNGファイルを
    // stbi_loadで読み込んだ時に返すデータがRGBAではなくBGRAになってしまう。
  return 0;
}();

vke_stb_image::vke_stb_image(std::string const& filename)
{
  std::string const buf = vke_load_file(filename);
  int w = 0;
  int h = 0;
  int ch = 0;
  int desired_channels = 4;
  m_data = stbi_load_from_memory(
    reinterpret_cast<stbi_uc const *>(buf.data()),
    static_cast<int>(buf.size()), &w, &h, &ch, desired_channels);
  if (!m_data) {
    throw std::runtime_error("vke_stb_image: failed to load: " + filename);
  }
  VKE_ASSERT(w > 0 && h > 0 && ch > 0);
  m_width = static_cast<size_t>(w);
  m_height = static_cast<size_t>(h);
  // 返されるデータはdesired_channelsに指定されたフォーマットになっている。
  m_channels = static_cast<size_t>(desired_channels);
}

vke_stb_image::~vke_stb_image()
{
  if (m_data) {
    stbi_image_free(m_data);
  }
}

size_t
vke_stb_image::num_bytes() const
{
  return static_cast<size_t>(m_width) * static_cast<size_t>(m_height)
    * static_cast<size_t>(m_channels);
}

vke_resource_cpu_buffer_ptr
vke_load_image(std::string const& filename)
{
  vke_stb_image_ptr img = std::make_shared<vke_stb_image>(filename);
  #if 0
  {
    std::string s = img->get_data_as_string();
    if (s.size() >= 4) {
      for (size_t i = 0; i < 4; ++i) {
        VKE_LOG_TRACE("img ", (int)s[i]);
      }
    }
  }
  #endif
  vke_image_allocated::builder b = { };
  b.ci_allocation.usage = VMA_MEMORY_USAGE_GPU_ONLY;
  b.ci_image.imageType = VK_IMAGE_TYPE_2D;
  b.ci_image.extent.width = static_cast<uint32_t>(img->get_width());
  b.ci_image.extent.height = static_cast<uint32_t>(img->get_height());
  b.ci_image.extent.depth = 1;
  b.ci_image.format = VK_FORMAT_R8G8B8A8_UNORM;
  b.ci_image.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
  b.m_subresource_range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  return std::make_shared<vke_resource_cpu_buffer>(filename,
    std::make_shared<vke_resource_image>(vke_resource_image::builder({
      .m_name = filename,
      .b_image = b,
      .m_record_size = 4,
      .m_frequently_updated = false,
    })),
    img->get_data_as_string()
  );
}
