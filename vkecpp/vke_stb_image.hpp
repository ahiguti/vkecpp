#ifndef VKE_STB_IMAGE_HPP
#define VKE_STB_IMAGE_HPP

#include <stb_image.h>
#include <vkecpp/vke_resource_cpu_buffer.hpp>
#include <vkecpp/vke_resource_image.hpp>

extern int vke_stb_init;

struct vke_stb_image : private noncopyable {
  vke_stb_image(std::string const& filename);
  ~vke_stb_image();
  std::string get_data_as_string() const {
    return std::string(static_cast<char const *>(m_data), num_bytes());
  }
  void const *data() const { return m_data; }
  size_t num_bytes() const;
  size_t get_width() const { return m_width; }
  size_t get_height() const { return m_height; }
  size_t get_channels() const { return m_channels; }
private:
  void *m_data = nullptr;
  size_t m_width = 0;
  size_t m_height = 0;
  size_t m_channels = 0;
};
typedef std::shared_ptr<vke_stb_image> vke_stb_image_ptr;

vke_resource_cpu_buffer_ptr
vke_load_image(std::string const& filename)
;

#endif

