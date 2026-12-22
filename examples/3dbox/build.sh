#!/bin/sh
# Build the 3dbox demo: compile shaders, then safec build.
set -e
cd "$(dirname "$0")"
SAFEC=../../compiler/build/safec
TARGET=linux-x86_64
case "$(uname -m)" in
  aarch64|arm64) TARGET=linux-aarch64 ;;
esac
glslc --target-env=vulkan -fshader-stage=vertex shaders/shader.vert -o shaders/vert.spv
glslc --target-env=vulkan -fshader-stage=fragment shaders/shader.frag -o shaders/frag.spv
"$SAFEC" build --target "$TARGET" main.sc -o 3dbox \
  --ld-flag -lvulkan --ld-flag -lglfw --ld-flag -ldl --ld-flag -lm
