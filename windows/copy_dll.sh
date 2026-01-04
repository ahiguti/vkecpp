#!/bin/bash

# SDL2のdllを実行形式と同じフォルダへコピーする。Nsightを使うときに使う。

cd `dirname $0`
drive="c:"
is_wsl=`uname -r | grep microsoft`
if [ "$is_wsl" != "" ]; then
        drive="/mnt/c"
fi

mkdir -p ./x64/Release
mkdir -p ./x64/Debug
#cp "$drive/VulkanSDK/1.4.313.0/Bin/SDL2.dll" ./x64/Release/
#cp "$drive/VulkanSDK/1.4.313.0/Bin/SDL2d.dll" ./x64/Debug/
for ext in dll exp lib pdb; do
  cp "$drive/build/SDL3/VisualC/x64/Release/SDL3.$ext" ./x64/Release/
  cp "$drive/build/SDL3/VisualC/x64/Debug/SDL3.$ext" ./x64/Debug/
done

chmod 755 ./x64/Release/*.dll
chmod 755 ./x64/Debug/*.dll


