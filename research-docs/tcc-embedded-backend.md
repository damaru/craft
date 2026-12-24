# Evaluating TCC as an Embedded C Backend for Craft

Status: research note, 2026-12-24.

Sources:
- TCC project page: <https://bellard.org/tcc/>
- Craft compiler: `compiler/src/driver/ccdrv.h`, `ccprobe.c`, `ccinv.c`, `ccflags.c`, `compiler/src/lower/`, `compiler/runtime/`
- Related plan: `docs/plans/embedded-toolchain-image.md`

This is non-normative. TCC behavior and licensing should be checked against the exact pinned TCC release before integration or distribution.

---

## 1. Question

Can Craft use Tiny C Compiler (TCC) / `libtcc` to make the `craft` executable more self-contained, especially for the embedded-toolchain single-binary plan?

Short answer: **Yes, as an optional embedded C backend for supported host targets, not as a universal replacement for GCC/Clang.**

---

## 2. What TCC offers

TCC is a small, fast C compiler by Fabrice Bellard with:

- a C compiler and built-in assembler/linker,
- `libtcc`, an embeddable compilation/linking API,
- in-memory compilation/execution support (`tcc -run` / libtcc memory output),
- very fast compile times and a small footprint,
- support for a subset of GNU attributes and several host architectures, depending on the release.

For Craft, the useful integration shape is:

```text
craft (linked with libtcc)
  -> generate C for Craft units
  -> compile generated C + embedded runtime C with libtcc
  -> link with libc/startup files, or emit an object/executable
```

This could remove the requirement for an external `cc` in a copied `craft` binary on supported native targets.

---

## 3. What TCC helps with

### 3.1 Single-binary host builds

With `libtcc` linked into `craft`, `craft build` can operate without spawning `gcc`/`clang`. That complements `docs/plans/embedded-toolchain-image.md`:

- `std`/`prelude`/targets/`.crafti` still come from the embedded image or `ToolFS`;
- runtime headers and runtime C sources can be embedded and compiled by TCC instead of extracting prebuilt archives to a cache;
- a copied `craft` executable can run `check`, `build`, and `run`-style workflows on the host target.

### 3.2 Fast development builds

TCC's compile speed is useful for rapid edit/check/build loops where optimized code is not the priority.

### 3.3 Smaller build-time dependency

No `cc_probe` subprocess is required in the embedded-TCC mode. `CcInfo` would gain a TCC family/capability profile rather than probing GCC/Clang flags.

---

## 4. What TCC does not solve

### 4.1 Embedded toolchain files

TCC does not resolve `include(std/...)`, prelude units, target presets, or interface caches. The embedded image / `ToolFS` work from `docs/plans/embedded-toolchain-image.md` is still required.

### 4.2 Cross compilation

TCC's built-in linker is oriented to supported host/native targets (not a general GCC/Clang cross-toolchain replacement). Cross-compiling or targeting an unsupported OS/architecture still needs the system C compiler/sysroot. A one-target embedded binary is therefore the realistic first goal.

### 4.3 libc and startup files

TCC still needs the target C library and headers (or a bundled minimal sysroot) and normal startup/linker inputs. It does not make Craft independent of libc; it only removes the C compiler frontend from the dependency list.

### 4.4 Optimization and benchmark parity

TCC output is generally much slower than GCC/Clang `-O2`/`-O3`. Craft's `--release` benchmark results (for example `nbody`, `spectralnorm`) depend on GCC/Clang optimization and builtin lowering. TCC should not be the default for optimized/release benchmark builds.

---

## 5. Compatibility with Craft's generated C

Craft emits portable C99 plus target extensions. The following constructs need explicit validation against the pinned TCC version:

### 5.1 C language features

- C99 designated initializers and compound literals
- `restrict`, `inline`, variadic macros, `stdint.h`/`stddef.h`
- `_Static_assert` / `_Generic` if emitted/required by runtime or generated code
- `#pragma STDC FP_CONTRACT OFF` handling (TCC may ignore/warn)
- `__attribute__((...))` forms:
  - `always_inline`, `noreturn`, `cold`, `hot`, `noinline`
  - `packed`, `aligned`
  - `section`, `weak`, `used`, `naked`, `interrupt`
  - `target("...")`
  - `vector_size(N)`

Craft's `runtime/include/craft_base.h` currently defines `SC_ALWAYS_INLINE` with `inline __attribute__((always_inline))` on compilers that support it. The lowering also emits `__attribute__((target("fma")))` and `vector_size` for SIMD/vector helpers. TCC support for these is incomplete or version-dependent, so a capability profile is mandatory:

- **Supported subset:** scalar C99 code, normal structs/enums, runtime modules that do not need advanced attributes/SIMD.
- **Unsupported/fallback:** `vec(T, N)`, target features, inline asm, special sections/interrupt/naked functions, and any attribute TCC rejects. In `--cc=tcc` mode these should produce a clear capability error or automatically fall back to the system compiler when available.
- **Strict C validation:** Craft currently uses `-Wall -Wextra -Wpedantic -Werror` for `--strict-c` checks. TCC's warning/flag model differs; `--strict-c` should either remain GCC/Clang-only or use a separate validation configuration.

### 5.2 Runtime C and libc headers

Craft runtime sources use POSIX/stdio APIs (`fopen`, `fwrite`, `flockfile`, signals, sockets, etc.). TCC must find compatible system headers and link libc/startup objects. On a minimal copied binary target where headers are absent, a bundled sysroot/headers may be needed; this is separate from embedding TCC itself.

### 5.3 Compiler API abstraction

`compiler/src/driver/ccdrv.h` currently models `CcFamily` and `CcInfo` for GCC/Clang/MSVC probing and flag construction. TCC integration requires:

- detecting TCC (`tcc -v`/version parsing) or using a build-time selected embedded-TCC driver;
- a TCC flag profile (`-std=c99`, warning flags omitted/adapted, `-lm`/link flags, include/library paths);
- an in-process `libtcc` path that does not invoke `cc_inv_compile`/`cc_inv_link` subprocesses;
- reporting TCC capabilities/flags in the build report and configuration hash;
- keeping system-GCC/Clang mode as the default for `--release`, `--strict-c`, and cross-target builds.

---

## 6. Licensing considerations

TCC is distributed under the **GNU Lesser General Public License v2.1** (LGPL-2.1; verify the exact release's `COPYING`).

Integrating `libtcc` into a single `craft` executable requires attention to LGPL obligations:

- **Static linking into `craft`:** LGPL generally requires allowing users to relink the application against a modified library (for example, providing object files and relinking instructions or source availability for the library) and preserving notices/license text.
- **Dynamic linking / separate library:** shipping `libtcc` as a separate shared library or companion executable can simplify relinking obligations; distribution still needs license notices and the LGPL text.
- **Source distribution:** if the project distributes a binary containing TCC, include TCC's license/notices and comply with the chosen linking/distribution model.

This should be reviewed before shipping a single static `craft` binary. The license does not block development or an optional build, but it affects packaging.

---

## 7. Possible integration design

### 7.1 Build-time modes

Add an optional build mode:

```text
CRAFT_EMBED_TCC=0   # default: system cc (GCC/Clang/MSVC)
CRAFT_EMBED_TCC=1   # build craft with linked libtcc; embedded-TCC backend available
```

or ship a separate `libtcc` shared library loaded by a `craft` build with `--cc=embedded-tcc`.

### 7.2 Driver abstraction

Add `CC_TCC` / `CC_EMBEDDED_TCC` to `CcFamily` / `CcInfo` capabilities:

- `can_compile`, `can_link`, `can_vector`, `can_target_attr`, `can_section`, `can_asm`, `can_strict_warnings`, `supports_c99`, etc.
- `cc_inv_compile` / `cc_inv_link` continue for external TCC.
- A new in-process path (`cc_embed_tcc_compile/link`) feeds generated C and embedded runtime C to `libtcc`, handles include paths and libraries, and returns the same diagnostics/exit-code contract to the driver.

### 7.3 Embedded runtime

In embedded-TCC mode, the toolchain image can carry:

- `runtime/include/*.h` (for generated C preprocessor includes and TCC's own include search),
- runtime C sources (`craft_rt.c`, `craft_math*.c`, etc.) compiled by TCC,
- any target/startup metadata needed for linking.

This can replace runtime archive extraction in the embedded-toolchain plan for the supported host target, while system GCC/Clang builds keep using the existing archive path.

### 7.4 CLI

Possible surface:

```sh
craft build --cc=auto file.craft       # prefer system cc, fallback as configured
craft build --cc=tcc file.craft        # external tcc
craft build --cc=embedded-tcc file.craft
craft build --cc=system file.craft
```

The default should remain `auto`/system GCC or Clang until TCC compatibility and benchmarks are validated.

---

## 8. Test plan for a prototype

1. Build a minimal `libtcc` embedding proof: compile `hello.c` and link a native executable on the host.
2. Run generated C from Craft `examples/` (hello, arithmetic, structs, slices, `std/io` if runtime compiled) through TCC.
3. Compare generated-C feature coverage: attributes, `-lm`, POSIX runtime units, `std/math` system-libm wrappers, varargs/`printf`.
4. Add a capability matrix test that rejects unsupported features cleanly.
5. Run the full Craft conformance suite with `craft check` (no C backend) and a smoke/CLI subset with `craft build --cc=embedded-tcc`.
6. Measure compile speed and resulting binary performance vs GCC/Clang; keep release/benchmark builds on GCC/Clang.
7. Verify a copied `craft` binary in an empty directory with no system `cc` can `craft build` a hello/std program using embedded-TCC mode (where libc/headers/startup are available).

---

## 9. Recommendation

- **Adopt TCC as an optional backend**, not as a replacement for GCC/Clang.
- **Keep `docs/plans/embedded-toolchain-image.md`'s ToolFS/std/prelude/interface image work**; TCC only replaces the external C compile/link part for supported host targets.
- **Use system GCC/Clang by default** for optimization, benchmarks, strict-C checking, target features/SIMD, and cross compilation.
- **Add embedded-TCC after the base embedded image and runtime extraction plan is stable**, as Stage 5, with capability fallback and explicit LGPL packaging.

This gives a practical path to a self-contained host `craft` binary without giving up GCC/Clang-quality release output or full target support.
