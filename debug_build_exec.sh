#!/bin/bash

cd "$(dirname "$0")"

export CONFIG=Debug
#export VK_LOADER_DEBUG=all
exec ./build_exec.sh
