#!/bin/bash

apt update && apt upgrade

apt install xz-utils \
libglm-dev cmake libxcb-dri3-0 libxcb-present0 libpciaccess0 \
libpng-dev libxcb-keysyms1-dev libxcb-dri3-dev libx11-dev g++ gcc \
libwayland-dev libxrandr-dev libxcb-randr0-dev libxcb-ewmh-dev \
git python-is-python3 bison libx11-xcb-dev liblz4-dev libzstd-dev \
ocaml-core ninja-build pkg-config libxml2-dev wayland-protocols \
python3-jsonschema \
clang-format qtbase5-dev qt6-base-dev

# メモ: VulkanSDKのインストール
# mkdir ~/build/vulkansdk
# cd ~/build/vulkansdk
# tar xf ~/Downloads/vulkansdk-linux-x86_64-1.4.335.0.tar.xz
#  (.bashrc)
#  VULKAN_SDK_SETUP=~/build/vulkansdk/1.4.335.0/setup-env.sh
#  if [ -f "$VULKAN_SDK_SETUP" ]; then
#    source "$VULKAN_SDK_SETUP"
#  fi

# メモ: SDL3をソースからmake installでインストール
# cd ~/build/SDL3
# mkdir build
# cd build
# cmake .. && make -j && sudo make install

