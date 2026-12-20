# Proposal: Resolve Spec Drift in Math Binding (`core-math`) and Fix the GC Binding C-ABI

Status: **Adopted and implemented (2026-12-20)** — `spec/stdlib.md` aligned to `core-math`, `sc_gc_abi_1`/`sc_gc_collect`/`sc_gc_heap_size` added to `safec_gc.h`.
Target phase: **M8 (`link-bindings` — Tier 5, order #17; `stdlib.md` `core-math` doc fix can land anytime)** — lock `safec_gc.h` and `sc_gc_abi_1` before implementing M8's binding headers.
Amends: `spec/stdlib.md` §2; `spec/bindings.md` §1.2, §4.2–§4.4; `spec/todo.md`.

---

## 1. Problem

Two concrete specification inconsistencies and unfinished contracts currently exist across `spec/stdlib.md` and `spec/bindings.md`:

1. **Math binding contradiction:**
   - `spec/modules-and-tooling.md` §5 and `spec/bindings.md` §5 specify `--math-binding=core-math|system`, defaulting to bundled C99 **CORE-MATH**.
   - `spec/stdlib.md` §2 (row `std/math`) still states: `default bundled fdlibm (--math-binding=fdlibm|system, Q172)`.
2. **Unfixed GC binding C-ABI and missing ABI marker:**
   - `spec/bindings.md` §4.2–§4.4 explicitly leave the exact C function names and signatures for GC allocation (`gc.new`), traced-uncollectable allocation (`box` of GC-carrying `T`), and thread stack registration unspecified.
   - `spec/bindings.md` §1.2 defines link-time ABI markers `sc_thread_abi_1` and `sc_os_abi_1`, but defines **no** `sc_gc_abi_1` marker—meaning a unit compiled against one GC binding ABI can silently link against an incompatible GC binding archive without triggering **E406**.
3. **Stale `spec/todo.md`:**
   - `spec/todo.md` lists only legacy prototype item #8 as open, obscuring actual open spec contracts (`bindings.md` §4, `spec/lib/OPEN-QUESTIONS.md`, candidate stdlib modules).

---

## 2. Design

### 2.1 Align `spec/stdlib.md` with CORE-MATH
Update `spec/stdlib.md` §2 (`std/math`) to specify `--math-binding=core-math|system` (default `core-math`), matching `spec/bindings.md` §5 and `spec/modules-and-tooling.md` §5.

### 2.2 Fix the GC Binding C-ABI (`safec_gc.h`)
Standardize the pure-C99 GC binding header (`safec_gc.h`, including only `<stddef.h>` and `<stdint.h>`) to match the exact discipline of `safec_thread.h` and `safec_os.h`:

```c
/* safec_gc.h — pure C99, no <gc.h> or platform headers */
#include <stddef.h>
#include <stdint.h>

extern const int sc_gc_abi_1;

/* Initialisation (called first in sc_program_init when GC is linked). Idempotent. */
void sc_gc_init(void);

/* Collected heap allocations (for gc(T) and Dyn heap objects).
   Aborts via sc_platform_abort on OOM. Returns zero-initialised memory. */
void *sc_gc_alloc(size_t size, size_t align);
void *sc_gc_alloc_atomic(size_t size, size_t align);   /* pointer-free payload */
void *sc_gc_realloc(void *ptr, size_t new_size, size_t align);

/* Traced-uncollectable allocations (for box/Vec/Map holding GC-carrying T).
   Scanned as GC roots; explicitly freed with sc_gc_free_uncollectable. */
void *sc_gc_alloc_uncollectable(size_t size, size_t align);
void *sc_gc_realloc_uncollectable(void *ptr, size_t new_size, size_t align);
void  sc_gc_free_uncollectable(void *ptr);

/* Explicit root registration (for static/global GC-carrying slots, if any). */
void sc_gc_add_roots(void *low, void *high);
void sc_gc_remove_roots(void *low, void *high);

/* Thread registration hook called by safec_thread when spawning/attaching threads.
   Runs fn(arg) with the current thread's stack registered with the collector. */
typedef void *(*sc_gc_thread_fn)(void *arg);
void *sc_gc_run_registered(sc_gc_thread_fn fn, void *arg);

/* Diagnostics / explicit collection (for std/gc or testing). */
void   sc_gc_collect(void);
size_t sc_gc_heap_size(void);
```

**Link-time ABI check:** Every unit emitting a GC allocation or traced-uncollectable allocation references `sc_gc_abi_1`, matching `sc_thread_abi_1` and `sc_os_abi_1` (mismatch is **E406**).

**Thread-binding coordination:** When both GC and a multi-threaded binding (`posix`/`c11`) are linked, `sc_program_init` calls `sc_gc_init()` *before* `sc_thread_init()` (already mandated by `bindings.md` §1.7), and `sc_thread` invokes `sc_gc_run_registered` via a weak/link-time hook (or `sc_thread_set_gc_trampoline` called from `sc_gc_init()`) so `safec_thread` never hard-depends on `safec_gc`.

---

## 3. Proposed Specification Changes

1. **`spec/stdlib.md` §2:** Replace `default bundled fdlibm (--math-binding=fdlibm|system, Q172)` with `default bundled CORE-MATH (--math-binding=core-math|system, Q172)`.
2. **`spec/bindings.md` §1.2:** Add `sc_gc_abi_1` to the ABI link marker table.
3. **`spec/bindings.md` §4.2–§4.4:** Replace the placeholder prose with the normative `safec_gc.h` function table above, including alignment guarantees, OOM abort behavior, and the `sc_thread_set_gc_trampoline` registration protocol.
4. **`spec/todo.md`:** Add a short "Open Spec Contracts" pointer list linking to `spec/lib/OPEN-QUESTIONS.md`, `compiler/docs/spec-issues.md`, and active proposals so `todo.md` accurately reflects spec status.

---

## 4. Compatibility, Migration & Open Questions

- **Compatibility:** Eliminates a direct contradiction in the math-binding flag name and unblocks implementing the Boehm GC binding (`--gc-binding=boehm`) and custom GC bindings with a stable C99 ABI.
- **Open Question:** Should `sc_gc_alloc` guarantee alignment up to `sc_max_align_t` only (returning error/trap if `align > sc_max_align_t`), or support over-aligned allocations via padding + header? Recommendation: guarantee up to `sc_max_align_t` in ABI v1, and reject over-aligned `gc(T)` at compile time with **E405** unless supported by the binding.
