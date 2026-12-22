#!/bin/sh
# Build the 3dbox demo: compile shaders, then craft build.
set -e
cd "$(dirname "$0")"
CRAFT=../../compiler/build/craft
TARGET=linux-x86_64
case "$(uname -m)" in
  aarch64|arm64) TARGET=linux-aarch64 ;;
esac
glslc --target-env=vulkan -fshader-stage=vertex shaders/shader.vert -o shaders/vert.spv
glslc --target-env=vulkan -fshader-stage=fragment shaders/shader.frag -o shaders/frag.spv
"$CRAFT" build --target "$TARGET" main.craft -o 3dbox \
  --ld-flag -lvulkan --ld-flag -lglfw --ld-flag -ldl --ld-flag -lm
