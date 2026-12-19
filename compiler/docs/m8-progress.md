# M8 Linking, Capabilities & Bindings — Progress Report

Branch: `m8-caps-math` (merged to `master` at `b72b5b6`)
Reference: `spec/bindings.md`, `spec/lib/math.md`, `spec/lib/target.md`

## Completed

| Area | Files | Verification |
|---|---|---|
| **Capability engine (`src/caps/`)** | `src/caps/caps.h`, `caps.c`, `capmap.c`, `caps_close.c`, `capmsg.c` | `make test-unit ONLY=test_caps` PASS (ASan+UBSan), `hdrcheck` PASS |
| **Exact math runtime (`libsc_math_exact.a`)** | `runtime/include/safec_math.h`, `runtime/math/exact/exact_priv.h`, 30 one-function-per-file C99 sources (`sqrt`, `fma`, `fmod`, `ldexp`, `frexp`, `modf`, `round`, `round_even`, `floor`, `ceil`, `trunc`, `fabs`, `copysign`, `fmin`, `fmax` f64/f32; zero libm symbols) | `make test-rt-math` PASS (bit-exact vs `<math.h>`, ASan+UBSan), `tests/runtime/hdrcheck.sh` PASS |
| **System math forwarders (`libsc_math_system.a`)** | 46 one-function-per-file forwarders in `runtime/math/system/` + `mk/z_rt_math.mk` | `make test-rt-math` PASS |
| **`none` OS stubs (`libsc_os_none.a`)** | `runtime/tools/genstub.c`, `mk/z_rt_none.mk` (82 generated one-function-per-object stubs from `safec_os.h`) | `make build/rt/libsc_os_none.a` PASS |
| **Boehm GC adapter (`libsc_gc_boehm.a`)** | `runtime/gc/boehm/*.c` (8 one-function-per-file sources), `mk/z_rt_gc.mk`, `tests/runtime/test_gc_boehm.c` | `make test-rt-gc` PASS (real bdw-gc + pthread registration) |
| **POSIX thread binding (`libsc_thread_posix.a`)** | `runtime/thread/posix/{safec_thread_conf.h,posix_priv.h,posix_core.c,posix_sync.c,posix_chan.c,atomic_ops.c}`, `mk/z_rt_thread.mk`, `tests/runtime/test_thread_posix.c` | `make test-rt-thread-posix` PASS (ASan+UBSan+LSan) |
| **Binding table & FFI header emitter** | `src/driver/bindtab.{h,c}`, `src/driver/hdr_emit.{h,c}`, `tests/unit/test_m8_bind_hdr.c` | `make test-unit ONLY=test_m8_bind_hdr` PASS |

## Remaining (Waiting on M6e)
- CLI options (`--gc-binding`, `--thread-binding`, `--os-binding`, `--math-binding`, `--check-target`, `--emit-lib`, `--emit-header`) and M6 wiring hooks (`sumry.h`/`sumry_note.c`, `lchk_coh.c`, `lchk_pairs.c`, `link_run.c`, `link_set.c`, `target_caps.c`).
- C11 `<threads.h>` binding (`runtime/thread/c11/`) and CORE-MATH upstream vendoring (`runtime/math/core/`).
- `tests/link/` and `tests/freestanding/` end-to-end suites.
