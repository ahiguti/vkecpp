#!/bin/bash

cd "$(dirname "$0")"

is_wsl=`uname -r | grep microsoft`
is_cygwin=`uname | grep CYGWIN`
is_macos=`uname | grep Darwin`
is_linux=`uname | grep Linux`

if [ "$is_wsl" != "" ]; then
  # WSL2: Use mingw cross-compiler to build Windows executable
  ./unix/build_mingw.sh "$@"
elif [ "$is_cygwin" != "" ]; then
  # Cygwin: Use Visual Studio
  ./windows/build_windows.sh "$@"
else
  ./unix/build_unix.sh "$@"
fi

