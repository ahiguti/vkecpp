
#include <vkecpp/vketest_example.hpp>

#include <SDL3/SDL_main.h>

/* 下のmainはプリプロセッサによってSDL_mainに置き換えられ、実際のmain関数の
 * 定義などのプラットフォーム毎のエントリポイントはSDLが持つ */
int main(int argc, char *argv[])
{
  std::vector<std::string> args(argv, argv + argc);
  return vketest_example_main(args);
}