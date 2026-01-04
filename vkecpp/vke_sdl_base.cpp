#include <vkecpp/vke_sdl_base.hpp>

vke_sdl_iostream::vke_sdl_iostream(std::string const& filename,
  std::string const& mode)
  : m_filename(filename), m_stream(nullptr)
{
  /* SDLのIO関数はスレッドセーフではないと明記されているが、
   * インスタンスを複数スレッドから同時アクセスしなければ安全。*/
  m_stream = SDL_IOFromFile(filename.c_str(), mode.c_str());
  if (!m_stream) {
    throw std::runtime_error("vke_sdl_iostream: failed to open: "
      + m_filename + ": " + SDL_GetError());
  }
}

std::string
vke_sdl_iostream::read_all()
{
  Sint64 const sz = SDL_GetIOSize(m_stream);
  if (sz < 0) {
    throw std::runtime_error("vke_sdl_iostream: failed to get size: "
      + m_filename + ": " + SDL_GetError());
  }
  std::string buf(static_cast<size_t>(sz), 0);
  if (sz != 0) {
    size_t const rsz = SDL_ReadIO(m_stream, &buf[0], buf.size());
    if (rsz == 0) {
      throw std::runtime_error("vke_sdl_iostream: failed to read: "
        + m_filename + ": " + SDL_GetError());
    }
  }
  return buf;
}

vke_sdl_iostream::~vke_sdl_iostream()
{
  if (m_stream) {
    SDL_CloseIO(m_stream);
  }
}

std::string
vke_load_file(std::string const& filename, std::string const mode)
{
  vke_sdl_iostream f(filename, mode);
  return f.read_all();
}

void
vke_set_log_priority(int v)
{
  SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION,
    static_cast<SDL_LogPriority>(v));
}
