#!/bin/bash

cd "`dirname "$0"`"

rm -rf tmp
mkdir -p tmp
cd tmp

if [ ! -d "../assets/spot" ]; then
  wget https://www.cs.cmu.edu/~kmcrane/Projects/ModelRepository/spot.zip
  unzip spot.zip
  rsync -r spot/ ../assets/spot/
fi

if [ ! -d "../thirdparty/imgui" ]; then
  imgui_ver=1.92.5
  wget https://github.com/ocornut/imgui/archive/refs/tags/v${imgui_ver}.tar.gz
  tar xvfz v${imgui_ver}.tar.gz
  dst=../thirdparty/imgui
  mkdir "${dst}"
  cp imgui-${imgui_ver}/LICENSE.txt ${dst}
  cp imgui-${imgui_ver}/*.cpp ${dst}
  cp imgui-${imgui_ver}/*.h ${dst}
  cp imgui-${imgui_ver}/backends/imgui_impl_sdl3.* ${dst}
  cp imgui-${imgui_ver}/backends/imgui_impl_vulkan.* ${dst}
  cp imgui-${imgui_ver}/misc/cpp/imgui_stdlib.* ${dst}
fi

if [ ! -d "../thirdparty/tinyobjloader" ]; then
  tol_ver=2.0.0rc13
  wget https://github.com/tinyobjloader/tinyobjloader/archive/refs/tags/v${tol_ver}.tar.gz
  tar xvfz v${tol_ver}.tar.gz
  dst=../thirdparty/tinyobjloader
  mkdir "${dst}"
  cp tinyobjloader-${tol_ver}/LICENSE ${dst}
  cp tinyobjloader-${tol_ver}/tiny_obj_loader.* ${dst}
fi

if [ ! -d "../thirdparty/stb" ]; then
  stb_ver=f1c79c02822848a9bed4315b12c8c8f3761e1296
  wget https://github.com/nothings/stb/archive/${stb_ver}.tar.gz
  tar xvfz ${stb_ver}.tar.gz
  rsync -r stb-${stb_ver}/ ../thirdparty/stb/
fi
