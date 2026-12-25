# Proposal: Full `std` API Access in `comptime` via SIR VM & Capability Gates

Status: **Draft proposal** (not adopted).
Amends/relates: `spec/language.md` §10 (`comptime` & `meta`), `spec/grammar.md` (`pragma`), `compiler/src/ct/`, `compiler/src/sir/`, `compiler/std/vm.craft`, `docs/plans/syntax-lib-and-dyn-vm.md`.
Motivation: Today's `comptime` evaluator (`compiler/src/ct/`) is a pure HIR value interpreter without linear memory, raw pointer provenance, `Drop`, or host FFI dispatch. As a result, most `std` modules (`Vec`, `String`, `Map`, `json`, `fmt`, `fs`, `os`, `net`, `process`) cannot be called at compile time. With a self-hosted Craft compiler and a shared SIR bytecode VM, Craft can support **all pure/generic `std` APIs deterministically** and **any effectful OS/FFI `std` API under explicit capability gates**.

---

## 1. Problem

Calling `std` from `comptime` currently fails for two distinct reasons:

1. **Pure data-structure & generic `std` (`Vec<T>`, `String`, `Map<K, V>`, `Box<T>`, `slice`, `utf8`, `fmt`, `json`, `hash`, `encoding`, `math`):**
   - Implemented using `unsafe`, raw `ptr T` arithmetic, `Drop`, and C memory primitives (`alloc`/`realloc`/`free`/`memcpy`/`memmove`/`memcmp`/`memset`).
   - `CtVal` has no byte-addressable linear memory or pointer provenance, and `ct/` does not execute destructors or trait-object (`dyn`) calls.
2. **Effectful / OS `std` (`fs`, `io`, `os`, `net`, `process`, `time`, `rand`, `sync`, `thread`):**
   - Calls into `extern "C"` shims in `libcraft.a` / libc.
   - Allowing unrestricted host calls breaks reproducible builds, cross-compilation (host vs. target ABI), incremental caching, and build security (arbitrary code execution during `craft check`).

---

## 2. Architecture: Shared Frontend + Typed SIR VM + Self-Hosted Host Bridge

### 2.1 Relationship to `std/vm`
`compiler/std/vm.craft` is a dynamically-typed `Dyn` scripting VM (`Null | Bool | Int(i64) | Float(f64) | Str | List | Map | Func`). It cannot directly execute statically-typed `comptime` Craft, which requires exact integer widths (`u8`..`u128`), target struct layouts/alignment, generics, raw pointers, and `meta.Type`/`meta.Tokens`.

In the self-hosted compiler, the two share infrastructure without compromising either's semantics:
- **Shared Frontend (`libcraft_syntax`)**: Both the compiler and `std/vm` use the single Craft-written lexer, parser, and AST.
- **Shared Execution/Sandbox Primitives**: Fuel accounting, host-call ABI, and capability gating follow one design.
- **Typed SIR Bytecode VM for `comptime`**: `comptime` functions lower through the existing HIR → SIR pipeline and execute on a typed SIR VM with simulated linear memory and target layout fidelity. (`std/vm` either remains a lightweight `Dyn` VM sharing the parser/sandbox or lowers `Dyn` ops onto the SIR VM.)

### 2.2 Tier 1: Pure & Generic `std` via CT Linear Memory (Always Available)
Give the CT SIR VM a deterministic, Miri-style virtual memory model:
- **Allocation Table**: `AllocId -> { bytes: []u8, align: usize, freed: bool, mutable: bool }`.
- **Pointer Provenance**: Raw pointers are `(AllocId, offset)`. Loads, stores, pointer arithmetic, and casts check bounds, alignment, mutability, and use-after-free.
- **Memory Intrinsics (~7 primitives)**: Intercept `mem.alloc`, `mem.realloc`, `mem.free`, `memcpy`, `memmove`, `memcmp`, `memset` inside the VM.
- **Full Feature Parity**: Execute `Drop` on scope exit (and reclaim/leak-check CT allocations at end of evaluation), support closures/vtable dispatch (`dyn`), and support deterministic IEEE-754 float ops (`std/math`).
- **Why interpret instead of calling host native code for generics**: Even in a self-hosted compiler, the compiler binary only contains monomorphisations for types *the compiler itself* used, not arbitrary user types like `Vec<MyStruct>`. Interpreting SIR over CT linear memory runs *any* user-instantiated generic `std` type with exact **target** ABI/layout/endianness.
- **Escape / Const-Baking Boundary**:
  - Values that escape a `comptime` expression into a runtime `const` must either be plain value types (integers, floats, structs/arrays/tuples of values, `str(static)`, static slices) or explicitly "baked" from CT heap allocations into immutable `.rodata` slices/strings (mutable or dangling CT pointers are rejected at the boundary).

### 2.3 Tier 2: Effectful / OS `std` via Self-Hosted Capability Bridge
Once the compiler is self-hosted in Craft, the compiler binary already links `std` (`std/fs`, `std/os`, `std/io`, `std/net`, `std/process`, `std/time`, `std/rand`, `std/math`). Because these OS APIs operate on concrete, non-generic types (`str`, `[]u8`, `i32`, `f64`, error enums):
- No `dlopen`, no invoking a C compiler mid-`comptime`, and no separate plugin ABI are needed.
- The SIR VM dispatches effectful `std` calls through a **capability-checked host bridge** directly to the compiler's own linked `std` implementation, marshaling concrete values between CT memory and host buffers.
- *(Pre-bootstrap in the C11 compiler, the same bridge can be backed by C runtime shims in `compiler/src/ct/` or an optional Wasm/WASI sandbox.)*

---

## 3. Capability Gates: Declaration vs. Grant

To prevent supply-chain attacks (where a third-party dependency silently runs network or filesystem I/O during `craft check`), capability gating separates **source declaration** from **build-time grant**:

### 3.1 Source Declaration (`pragma(comptime_cap(...))`)
A unit declares which non-pure capabilities its `comptime` code uses:

```craft
pragma(comptime_cap(fs_read));
pragma(comptime_cap(env));
```

- Checked statically by `sema`/`ct`: calling a capability-gated API in `comptime` without declaring the capability is a compile error (`E6xx`).
- Recorded in `.crafti` module interfaces so `craft audit` / build tools can inspect every transitive dependency's compile-time capabilities before executing anything.

### 3.2 Build-Time Grant (CLI / `craft.toml`)
Declaring a `pragma(comptime_cap(...))` **never grants permission by itself**. The user or workspace manifest must explicitly grant it:

```sh
craft build --allow-comptime=fs_read:./assets,env:BUILD_VERSION main.craft
```

```toml
# craft.toml
[comptime.capabilities]
fs_read = ["./assets", "./schemas"]
env = ["BUILD_VERSION", "GIT_SHA"]
```

### 3.3 Capability Taxonomy

| Capability | Default | Determinism / Cache Behavior | Covered `std` APIs |
|---|---|---|---|
| `pure` (implicit) | **Allowed** | Pure, fully cacheable | `vec`, `str`, `map`, `slice`, `utf8`, `fmt`, `hash`, `encoding`, `json`, `math`, `mem` (CT heap), `meta` |
| `fs_read` | Denied (scopeable to paths) | Tracked dependency (like `meta.embed`) | `std/fs` read-only ops, `std/path` metadata |
| `env` | Denied (scopeable to var names) | Tracked dependency (key → value hash) | `std/os.env` |
| `fs_write` | Denied (scopeable to out dir) | Impure / side-effecting | `std/fs` write/create/remove |
| `time` | Denied | Non-deterministic (disables caching unless pinned) | `std/time` |
| `rand` | Denied | Non-deterministic (unless seeded) | `std/rand` |
| `process` | Denied (scopeable to allowlist) | Non-deterministic (marks unit non-cacheable) | `std/process` |
| `net` | Denied (scopeable to hosts) | Non-deterministic (marks unit non-cacheable) | `std/net` |
| `ffi` | Denied | Unsafe / host-dependent | Arbitrary `extern "C"` calls |

---

## 4. Incremental Build & Cache Semantics

1. **Tracked deterministic capabilities (`fs_read`, `env`)**: Every host-bridge call logs `(kind, key, content_hash)` into the unit's `.crafti` / build-plan dependency manifest (extending the existing `meta.embed` tracking). Any change to a read file or env var invalidates the unit automatically.
2. **Non-deterministic capabilities (`time`, `rand`, `process`, `net`)**: Mark the unit as `impure_comptime` so incremental builds re-evaluate it unless explicitly pinned by the user.
3. **Host vs. Target Transparency**: `std/target` always reflects the **compilation target** (`TargetCfg`), while CT linear memory uses target pointer width and endianness. Host-bridge calls (`fs`, `env`, `process`) explicitly operate on the build host and are documented as host-side operations.

---

## 5. Phased Rollout

1. **Phase 1 — CT Linear Memory & `mem` Intrinsics (C11 compiler)**: Add `AllocId` table, pointer provenance, `alloc`/`realloc`/`free`/`memcpy`/`memmove`/`memcmp`/`memset`, and `Drop` to `compiler/src/ct/`. Unlocks `Vec`, `String`, `Map`, `fmt`, `utf8`, `hash`, `encoding`, `json`, and pure `std/math` in `comptime`.
2. **Phase 2 — Capability Pragmas & Grants**: Parse `pragma(comptime_cap(...))`, record capabilities in `.crafti`, add `--allow-comptime=...`, and wire `fs_read` + `env` with dependency tracking (unifying `meta.embed` under `fs_read`).
3. **Phase 3 — Typed SIR Bytecode VM & Self-Hosted Host Bridge**: Replace the HIR tree-walking CT interpreter with a typed SIR bytecode VM sharing `libcraft_syntax` with `std/vm`, and wire remaining capability-gated `std` modules directly to the self-hosted compiler's linked `std`.
