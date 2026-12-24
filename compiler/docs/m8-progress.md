# M8 Linking, Capabilities & Bindings — Progress Report

Branch: `master` (completed after M6e & M7e)
Reference: `spec/bindings.md`, `spec/lib/math.md`, `spec/lib/target.md`

## Completed

| Area | Files | Verification |
|---|---|---|
| **Capability engine (`src/caps/`)** | `src/caps/caps.h`, `caps.c`, `capmap.c`, `caps_close.c`, `capmsg.c` | `make test-unit ONLY=test_caps` PASS (ASan+UBSan), `hdrcheck` PASS |
| **Capability & CLI driver wiring** | `src/driver/options.{h,c}` (`--gc-binding`, `--thread-binding`, `--os-binding`, `--math-binding`, `--check-target`, `--emit-lib=static\|shared`, `--emit-header`), `src/driver/unit_pipe.c` (`summary_set_leaf_fn(capmap_leaf)` + E214 `--check-target` enforcement) | `test-unit`, `test-cli`, `hdrcheck` PASS |
| **Cross-unit coherence check** | `src/driver/lchk_coh.c` (rejects duplicate `(req, args)` implementations across `.crafti` units with `E_406`; Wave 3 fixed `(args ...)` inclusion in coherence keys) | `make test-unit ONLY=test_m8_coh` PASS (ASan+UBSan), `stdlib/ok_std_user_error` PASS |
| **Static/shared library & FFI header emission** | `src/driver/bindtab.{h,c}`, `src/driver/hdr_emit.{h,c}`, `src/driver/cmd_build.c` (`--emit-lib=static\|shared`, `--emit-header`) | `test_m8_bind_hdr` PASS, `tests/build/m8_lib_hdr/run.sh` PASS (C caller linked against both `libmylib.a` and `libmylib.so`) |
| **Exact math runtime (`libsc_math_exact.a`)** | `runtime/include/craft_math.h`, `runtime/math/exact/exact_priv.h`, 30 one-function-per-file C99 sources (`sqrt`, `fma`, `fmod`, `ldexp`, `frexp`, `modf`, `round`, `round_even`, `floor`, `ceil`, `trunc`, `fabs`, `copysign`, `fmin`, `fmax` f64/f32; zero libm symbols) | `make test-rt-math` PASS (bit-exact vs `<math.h>`, ASan+UBSan), `tests/runtime/hdrcheck.sh` PASS |
| **System math forwarders (`libsc_math_system.a`)** | 46 one-function-per-file forwarders in `runtime/math/system/` + `mk/z_rt_math.mk` | `make test-rt-math` PASS |
| **`none` OS stubs (`libsc_os_none.a`)** | `runtime/tools/genstub.c`, `mk/z_rt_none.mk` (82 generated one-function-per-object stubs from `craft_os.h`) | `make build/rt/libsc_os_none.a` PASS |
| **Boehm GC adapter (`libsc_gc_boehm.a`)** | `runtime/gc/boehm/*.c` (8 one-function-per-file sources, `sc_gc_abi_1`, `sc_gc_collect`, `sc_gc_heap_size`), `mk/z_rt_gc.mk`, `tests/runtime/test_gc_boehm.c` | `make test-rt-gc` PASS (real bdw-gc + pthread registration) |
| **POSIX thread binding (`libsc_thread_posix.a`)** | `runtime/thread/posix/{craft_thread_conf.h,posix_priv.h,posix_core.c,posix_sync.c,posix_chan.c,atomic_ops.c}`, `mk/z_rt_thread.mk`, `tests/runtime/test_thread_posix.c` | `make test-rt-thread-posix` PASS (ASan+UBSan+LSan) |
| **C11 `<threads.h>` binding (`libsc_thread_c11.a`, `ISS-758`)** | `runtime/thread/c11/{craft_thread_conf.h,c11_priv.h,c11_core.c,c11_sync.c,c11_chan.c,atomic_ops.c}`, `mk/z_rt_c11.mk`, `tests/runtime/test_thread_c11.c` | `make test-rt-thread-c11` PASS (ASan+UBSan+LSan) |
| **Standalone CORE-MATH transcendentals (`libsc_math_core.a`, `ISS-758`)** | `runtime/math/core/core_priv.h` + 46 per-function `sc_math_*.c` objects (standalone C99 f64/f32 transcendentals, zero `-lm` dependency), `mk/z_rt_math_core.mk`, `tests/runtime/test_math_core.c` | `make test-rt-math-core` PASS (ASan+UBSan) |

All M8 stages and optional follow-ups (`ISS-758`) are complete.
