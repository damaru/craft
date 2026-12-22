# SafeC compiler issues found building `examples/3dbox`

Found while writing a Vulkan + GLFW demo whose only `unsafe` code is confined
to `vulkan.sc`. Each entry: symptom, minimal trigger, workaround used.
All were worked around in the demo; none blocks `safec check` — the first
two only surface at C generation / link time, so `check` alone does not
catch them.

## SI-3dbox-1: opaque `extern "C"` types break C mangling in generic/array instantiations

**Symptom.** `safec build` fails at C compilation (`E405: C compiler rejected
generated C file`) with invalid typedefs such as:

```c
typedef struct sc_H5arrayGH3ptrGstruct VkImageEC16E { struct VkImage *a[16]; } sc_H5arrayGH3ptrGstruct VkImageEC16E;
typedef struct sc_U4coreU2scT6ResultGH5tupleGH3ptrGstruct VkBufferEH3ptrGstruct VkDeviceMemoryEEU6vulkanU2scT5VkErrE ...
```

The mangled name embeds the foreign type spelled as `struct VkImage` /
`struct VkBuffer` verbatim (with a space), which is not a valid C identifier.
Plain `ptr VkImage` fields and direct `extern "C"` calls lower fine; the
breakage appears when an opaque type occurs inside:

- an array type: `[N]ptr VkImage`, `[1]ptr VkBuffer`, … (any `N`)
- a generic instantiation: `Result(ptr VkShaderModule, E)`,
  `Result((ptr VkBuffer, ptr VkDeviceMemory), E)`

**Workaround used.** Store handle arrays as `[N]ptr void` and cast at the
`unsafe` call site; replace tuple/`Result(ptr VkX)` returns from helpers
with out-parameters (`ptr ptr VkX`) and `Result(void, VkErr)`.

## SI-3dbox-2: private `Drop` function referenced cross-unit links as `static`

**Symptom.** With

```safeC
fn app_drop(self: ^App) -> void { ... }          // private
satisfy Drop(App) { const drop = app_drop; }
```

in `vulkan.sc`, the generated `vulkan.c` defines `app_drop` as `static`,
but the generated `main.c` (which drops an `App` value returned from
`App.create`) emits an `extern` declaration and calls it → link error
`undefined reference to 'sc_...app_drop'`. `safec check` passes.

**Workaround used.** Declare the drop function `pub fn app_drop(...)`.
(Compare `compiler/std/arena.sc`, where `arena_drop` is also `pub`.)

## SI-3dbox-3: `safec build` reuses stale output / interfaces after source edits

**Symptom.** After editing `vulkan.sc` and re-running `safec build` (even
after `rm -rf build/`), the produced binary was byte-identical to the
previous one and did not contain the new code. A fresh rebuild only
picked up the edits after also deleting the generated `*.sci` files
next to the sources and passing `--force`.

**Workaround used.** `rm -rf build examples/3dbox/*.sci` and
`safec --force build ...` for every iteration. See `build.sh`.

## Non-issues (not compiler bugs, recorded to avoid re-investigation)

- `vkCmdBegin` / `vkCmdEnd` are macros in `<vulkan_core.h>` expanding to
  `vkBeginCommandBuffer` / `vkEndCommandBuffer`; the hand-written
  `extern "C"` declarations must use the real symbol names.
- `glfwInit()` returns `GLFW_TRUE` (1) on success, not 0 — the adapter
  checks `r == 0` for failure, not `r != 0`.
- In this headless environment `glfwCreateWindowSurface` returns
  `VK_ERROR_EXTENSION_NOT_PRESENT` (`-1000000001`) even from plain C
  with GLFW — the NVIDIA proprietary driver has no WSI surface under
  Xvfb / the dead Wayland socket. The demo is expected to run on a real
  desktop session; the failure is environmental, not a SafeC issue.
