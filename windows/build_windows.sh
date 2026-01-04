#!/bin/bash

PROJECT_NAME=vulkantest
CONFIG="${CONFIG:-Release}"

cd "$(dirname "$0")"

drive="c:"
is_wsl=`uname -r | grep microsoft`
if [ "$is_wsl" != "" ]; then
        drive="/mnt/c"
fi

mkdir -p ./x64/$CONFIG
rm -f ./x64/$CONFIG/*.exe

./copy_dll.sh

# chcp.com 65001
rm -f ./x64/$CONFIG/*.log
time "$drive/Program Files (x86)/Microsoft Visual Studio/2019/Professional/Common7/IDE/devenv.exe" "$PROJECT_NAME.sln" /Build "$CONFIG|x64"
ret=$?
if [ -f "./x64/$CONFIG/$PROJECT_NAME.log" ]; then
  cat "./x64/$CONFIG/$PROJECT_NAME.log"
fi
echo ret $ret
if [ "$ret" != 0 ]; then
  exit $ret
fi

export PATH="$PATH;$VK_SDK_PATH\\bin"
exec ./x64/$CONFIG/$PROJECT_NAME.exe $@

