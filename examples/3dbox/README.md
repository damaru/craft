# 3dbox — a rotating box in SafeC + Vulkan

A windowed Vulkan demo: a coloured cube (24 vertices, 36 indices, one
uniform buffer with the MVP matrix) drawn through a GLFW window and a
Vulkan swapchain, with a depth buffer.

## Safety boundary

- **`main.sc` is 100% safe** — no `unsafe`, no foreign calls, no raw
  pointers. It only supplies cube data and computes the MVP matrix.
- **`vulkan.sc` is the adapter.** Every `unsafe` block, every `extern "C"`
  Vulkan/GLFW call and every raw-pointer dereference lives there. It
  exposes a safe API (`App.create`, `App.frame`, `App.should_close`,
  `poll_events`) with opaque handles, checked `VkResult`s mapped to
  `VkErr`, and `Drop(App)` destroying all Vulkan objects in reverse
  creation order.

## Build & run

Prerequisites: a C compiler, `safec`, Vulkan SDK/loader (`libvulkan`),
GLFW 3, and `glslc`.

```sh
sh build.sh        # compiles shaders, then safec --force build
./3dbox            # shaders are embedded in the binary; any cwd works
```

The SPIR-V bytes are embedded at compile time with `meta.embed`, so the
binary has no runtime dependency on the `.spv` files or the working
directory. `build.sh` runs `glslc` before `safec build` so the embedded
bytes reflect the current GLSL sources.

Close the window to exit. On a headless machine with no GPU/WSI surface
(e.g. Xvfb + proprietary driver), creation fails cleanly with
`VK_ERROR_EXTENSION_NOT_PRESENT` — see `safec-issues.md`.

## Notes

- Single command buffer, re-recorded after `vkQueueWaitIdle` each frame:
  demo-simple, not a production frame pipeline. The UBO is written after the
  wait so the GPU is not reading it while it is updated.
- The window is created with `GLFW_NO_API`: GLFW's default OpenGL/EGL context
  is unnecessary for a Vulkan demo and can break window-surface creation on
  Wayland sessions with a non-working EGL stack.
- Back-face culling is disabled (`VK_CULL_MODE_NONE`) so winding order
  cannot hide faces.
- The model matrix is `translate(-3) * rotate_y * rotate_x` (rotations are
  applied before the translation, so the cube spins in place).
- Runs clean under `VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation` (0 errors).
- Compiler workarounds for opaque-type mangling are documented in
  `safec-issues.md`.
