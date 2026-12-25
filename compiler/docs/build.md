# Building and linking programs

This document describes the compiler driver's build and link layer: the
commands, their options, the output-directory layout, exit statuses and the
program checks run before an executable is produced.  Normative language and
tooling rules are in `spec/modules-and-tooling.md` §5 and `spec/language.md`
§2.1 and §2.4.

The driver turns each Craft source file (a unit) into a C99 translation and an
interface file (`.crafti`).  Interfaces are the only thing an importer reads to
type-check against another unit; staleness of an interface is decided from its
recorded source, import, configuration and embed hashes.  A program is the
import closure of the unit that defines `main`.

## 1. Commands

| Command | Inputs | Behaviour |
|---|---|---|
| `craft compile [OPTIONS] FILE.craft...` | Craft sources | Checks the first unit and writes its interface (`FILE.crafti`, or under `--sci-dir`), bringing imported units current first.  With `--dump-sci` the interface is written to stdout instead.  The unit's C translation is emitted by `build` (`--emit-c`/`--emit-only`). |
| `craft check [OPTIONS] FILE.craft` | Craft source | Parses, resolves and checks a unit without writing an executable.  Checker dumps (`--dump-consts`, `--dump-expanded`, `--dump-hir`, `--dump-sir`, ...) are options of this command. |
| `craft build [OPTIONS] FILE.craft [ARGS...]` | Craft main unit | Checks the program, emits C for the main unit and every reachable user unit, invokes the configured C compiler and links the executable against the runtime archive.  Trailing positional arguments are passed to the program when `--run` is used. |
| `craft link [OPTIONS] INPUT...` | `.craft`, `.crafti`, `.c`, `.o`, archives | Links already-compiled units: a `.craft` main gives a build plan (its units' objects must exist or be compilable from the out-dir C), `.crafti` interfaces contribute summaries and checks, and other files are passed to the linker.  Runs the program checks and generates `sc_program_init` before linking. |
| `craft demangle [NAME...]` | names or stdin | Reverses Craft C-name mangling. |
| `craft test` | — | Not implemented in this driver revision (exits 2). |
| `craft api FILE.craft` | Craft source | Prints public item signatures in text or `--json`. |
| `craft fmt [FILE|DIR...]` | Craft sources | Formats files/directories in place; `--check` lists differing files and exits 1; `--stdin` formats stdin to stdout. |
| `craft doc [--out DIR] [--format html\|md] PATH` | Craft files or workspace | Generates searchable HTML (default) or Markdown API pages from public HIR items and `///`/`//!` comments. |
| `craft lsp` | JSON-RPC on stdio | Runs the Craft language server (diagnostics, hover, definition, symbols, completion, references, rename, inlay hints, formatting). |

With no command name, `-o FILE` selects `build`; a checker dump option selects
`check`; otherwise the default command is `compile`.

### Building

`craft build MAIN.craft` emits C for the main unit and every reachable non-prelude
user unit, sharing one generated header (`<main>.h`) between a multi-unit
build, compiles each unit to an object and links the program.  `-o FILE` names
the executable; without `-o` the executable is named after the main unit's
basename stem.  `--run` runs the produced program afterwards and the driver
returns the program's exit status; arguments after the source are passed to
the program.

`--emit-c` and `--emit-only` stop after writing the C translations (and the
shared header in a multi-unit build), print each generated `.c` path on stdout
and do not invoke the C compiler.  `--keep-c` keeps generated C.

### Linking

`craft link` accepts any mix of:

- a `.craft` main file: the build plan is its import closure.  Unit objects are
  looked up in the output directory (`<unit>.o`); if an object is missing but
  `<unit>.c` exists it is compiled with the configured C compiler first.  A
  missing object for a planned unit is E406 and no executable is written.
- `.crafti` interfaces: their `@fnsum` and `@cexports` sections feed the linked
  set and program checks.  If `<name>.o` exists beside `<name>.sci` it is
  added to the link inputs.
- hand-written C files, object files and archives: passed through to the C
  compiler/linker, so a C host or C unit can be linked with Craft interfaces.

After the inputs are collected, the program checks of §5 run.  Then the link
step computes the linked binding set, generates `sc_program_init` (§6), and
invokes the C compiler as the linker.  The default executable name is `-o`
when given, otherwise the last planned unit name, otherwise `a.out`.

## 2. Options

### Target and compiler selection

| Option | Meaning |
|---|---|
| `--target NAME\|FILE` | Select a target preset in the toolchain's `targets/` directory, or a target description file when the value contains `/`.  The default is the host preset. |
| `--ptr-bits 32\|64` | Override the pointer width (and the matching `usize`/`isize` width). |
| `--target-key K=V` | Override one target key; repeatable. |
| `--release` | Disable debug assertions (`DEBUG` in the target configuration) and compile the emitted C with `-O2` by default (an explicit `--cc-flag=-O...` still wins). |
| `--freestanding` | Set `HOSTED` false; no hosted platform archive is linked and the program must provide the platform hooks. |
| `--test-mode` | Compile in test mode; recorded in the configuration hash. |
| `--no-rebuild` | Refuse stale interfaces with E404 instead of rebuilding them. |
| `--gc-binding NAME\|none`, `--thread-binding NAME\|none`, `--os-binding NAME\|none`, `--math-binding NAME\|none` | Select the runtime binding for that family. |
| `--cc PATH` | C compiler to probe and invoke (`CC` is the fallback; `build` also honours `CRAFT_CC`). |
| `--cc-flag FLAG` | Append one C compiler option; repeatable. |
| `--ld-flag FLAG` | Append one linker option/object; repeatable. |
| `--rt-lib DIR` | Directory containing `libcraft.a` (overrides the archive found relative to the toolchain). |
| `-I DIR` | Add a module search directory; also passed to the C compiler for `cinclude` headers. |

### Code generation and output

| Option | Meaning |
|---|---|
| `-o FILE` | Output executable path (also selects `build` when no command is named). |
| `--out-dir DIR` | Output directory: for `build` the same control as `--build-dir`; for `link` the directory holding objects and generated C. |
| `--build-dir DIR` | Build directory.  Naming both `--out-dir` and `--build-dir` with different values is a usage error (exit 2). |
| `-j N`, `--jobs N`, `-jN` | Build up to `N` independent units in parallel (default 1). Dependencies are still built first; diagnostics from concurrent units may interleave. |
| `--sci-dir DIR` | Write and look for interfaces under `DIR` instead of beside the sources.  Relative values are resolved at parse time and may not escape the working directory. |
| `--keep-c` | Keep generated C files (including `sc_program_init.c`). |
| `--emit-c`, `--emit-only` | In `build`, stop after emitting C and print generated `.c` paths on stdout; in `link`, `--emit-c` keeps the generated `sc_program_init.c`. |
| `--run` | For `build`, run the built program after linking. |
| `--report[=FILE]` | Write the fixed-order build report to `FILE`, or to stdout when `=FILE` is omitted.  `--report` to stdout cannot be combined with `--json`. |
| `--strict-c` | Pass `-Wall -Wextra -pedantic -Werror` to the C compiler for generated C. |
| `--no-line-directives` | Omit C `#line` references in emitted C. |
| `--restrict=on\|off` | Enable/disable C99 `restrict` on eligible parameters (default `on`; recorded in the configuration hash). |
| `--simd=portable\|vector_size` | Select portable SIMD lowering or the GCC/Clang `vector_size` extension (default from the target). |
| `--f-disable-boundscheck` | Accepted by the option parser for pipeline compatibility. |
| `--link`, `--no-link`, `--emit NAME` | Accepted by the option parser; build/link selection is described above. |
| `-v`, `--verbose` | Print generated C/header paths on stderr. |
| `--json` | Emit diagnostics as NDJSON on stdout; human diagnostics go to stderr otherwise. |
| `--lint NAME=LEVEL` | Set a lint level (`allow`, `warn`, `deny`); repeatable. |

C flags are composed from `--cc-flag`, then the whitespace-separated
`CRAFT_CFLAGS` environment variable, then the target file's `cflags`.  All
three sources are checked against the refused floating-point options below.
`--json` makes stdout a single NDJSON stream, so plain-text reports and dumps
that would write to stdout are refused with exit 2.

Environment variables read by the driver: `CC` (C compiler), `CRAFT_CC`
(preferred by `build`), `CRAFT_CFLAGS`, `CRAFT_HOME` (toolchain root),
`CRAFT_RT_LIB` (archive directory) and `TMPDIR` where a temporary
directory is needed.

## 3. Output directory layout

| Command | Directory | Files |
|---|---|---|
| `compile` | beside the source, or `--sci-dir DIR` with the source-relative path | `<unit>.sci` atomic interface; imported units' interfaces are brought current as needed. |
| `build` (single unit) | `--out-dir`/`--build-dir`, default `build/` | `<stem>.c`; executable at `-o` or `<stem>`. |
| `build` (multi-unit) | `--out-dir`/`--build-dir`, default `build/` | `<unit>.c` per unit, `<main>.h` shared header, `<unit>.o` per unit; executable at `-o` or `<main stem>`.  Unit output names are made unique when two sources share a basename. |
| `link` | `--out-dir`, else `--build-dir`, else `sc-out/` | `<unit>.o` (and `<unit>.strict.o` for a relaxed unit), input `.c`/`.o` files, generated `sc_program_init.c` (removed after linking unless `--keep-c`/`--emit-c`), executable at `-o` or default name. |

An interface is a versioned text file beginning `(sci N)` followed by sections
whose head is an `@` atom: M2's `@unit`, `@config`, `@imports`, `@decls`,
`@embeds` and `@cincs`, plus the C-side sections registered by the driver:
`@fnsum` (per-function capability uses and call edges), `@layout` (layout
checks) and `@cexports` (external C names defined, including hidden exports
under their recorded `cname`).  Interfaces are written atomically and are
deterministic; unknown future sections are preserved on rewrite.

A relaxed unit (`pragma(fp(contract))` or `pragma(fp(reassoc))`) emits its
own non-generic functions into `<unit>.c` and any generic instantiations it
needs into a separate `<unit>.strict.c`; the first is compiled with the
relaxed flags and the second with the strict flags (Q203).

## 4. Exit statuses

| Status | Meaning |
|---|---|
| `0` | Every unit compiled and every program check passed; the executable (or requested output) was written. |
| `1` | A diagnostic error was reported: compilation/type/borrow error, denied lint, a failed program check, or a stale interface refused under `--no-rebuild` (E404).  No executable is produced when a check fails. |
| `2` | Usage error, I/O failure of the tool, unreadable/malformed input or interface, or a C compiler/linker failure.  Linker failures are reported as E406 where the failure has a known classification. |

Diagnostics carry the codes of `spec/language.md` §15.2: build/link input
coding errors are E404 (cannot read/rebuild), E405 (C compiler rejected the
generated C or a layout width check), E406 (link/check failure), E408 (layout
model check) and E409/E410 (refused C option or unsupported lowering for the
compiler family).

## 5. Link checks

Every link runs the program checks in table order before producing an
executable.  A check failure reports E406 and returns exit status 1 without
writing the executable.  Status column reflects the merged M6d1 driver; later
milestones fill the stub rows.

| Order | Row | Spec check | What is checked | Failure diagnostic | Status |
|---|---|---|---|---|---|
| 1 | `cnames` | 2 | No two units emit an external definition of the same C name, read from each unit's `@cexports` section. | E406 naming the C name and both units (or a repeated name within one unit). | Implemented (`src/driver/lchk_cnames.c`). |
| 2 | `prelude` | 4 | Every unit was compiled against the same `prelude/laws.craft` SHA-256, read from `@laws`/`@config` records. | E406 naming the units and the differing hashes; a unit with no recorded hash disagrees with one that records it. | Implemented (`src/driver/lchk_prelude.c`). |
| 3 | `coherence` | 1 | Implementation coherence across units: uniqueness/non-overlap for each protocol and argument tuple, including functional-dependency `out` parameters. | E406. | Stub returning pass (`src/driver/lchk_coh.c`), filled by the coherence milestone. |
| 4 | `proofdeps` | 3 | For every law whose proof unfolds a `pub` function of another unit, the recorded body hash matches that unit's current interface. | E406. | Stub returning pass (`src/driver/lchk_proofdeps.c`). |
| 5 | `gate` | 5 | Law/proof obligation statuses recorded in the interfaces meet the requested gate level. | E406. | Stub returning pass (`src/driver/lchk_gate.c`). |

The execution order is `link_checks` table order: `cnames`, `prelude`,
`coherence`, `proofdeps`, `gate`; the first non-zero result stops the check
pass.  A malformed or unreadable interface encountered by a check is an input
error (exit 2).

## 6. Program initialisation and link composition

A binding is **linked** when it is selected by the target configuration and
used by a function reachable from `main`, computed from the per-function
`@fnsum` summaries (an OS-binding use also links a thread binding; the
`single` thread archive is the fallback when a requested archive is absent).
The link step generates one C file defining:

```c
void sc_program_init(int argc, char **argv);
```

It includes only the headers of the linked bindings and calls their
initialisers in fixed order:

1. `sc_gc_init()` — GC binding;
2. `sc_thread_init()` — thread binding, after a volatile read of the thread ABI
   marker `sc_thread_abi_1`;
3. `sc_os_init(argc, argv)` — OS binding, after a volatile read of the OS ABI
   marker `sc_os_abi_1`.

Parameters not used by a linked set are cast to `(void)`.  Generated `main`
calls `sc_program_init(argc, argv)` first (a `void` `main` returns 0; the
`i32` form returns its value).  There is no teardown sequence.

Link inputs are ordered with program objects before the runtime archives:
program objects (and `.strict.o` files), the compiled `sc_program_init`, then
archives in the order thread, GC, OS, math, trap, platform, mem — omitting
bindings not in the linked set, omitting the platform archive on a
freestanding target, and omitting the freestanding `mem` archive when the
target's `c_mem` capability is true.  `--ld-flag` values and target `link`
entries follow the inputs.

Linker text is classified into E406 diagnostics:

- unresolved `sc_platform_trap` / `sc_platform_abort` / `sc_platform_entropy`
  → "missing platform hook 'NAME'", noting that a freestanding program must
  define `sc_platform_trap` and `sc_platform_abort`;
- an undefined/mismatched binding ABI marker `sc_*_abi_<N>` → binding ABI
  mismatch naming the marker;
- a duplicate definition (`multiple definition`, `duplicate symbol`,
  `redefinition`, `already defined`) → duplicate external symbol;
- any other unresolved symbol → unresolved symbol;
- otherwise the linker text is reported as a general link failure.

## 7. C compiler invocation and floating-point policy

Before building, the driver probes the C compiler (`-dM -E -x c /dev/null`) to
record its family (GCC, Clang, MSVC or unknown), version and predefined-macro
hash, and `__FLT_EVAL_METHOD__`.  A non-zero `__FLT_EVAL_METHOD__` is E409.
The compiler identity, floating-point flags, `restrict` mode, SIMD mode and
per-unit relaxed mode are part of the configuration hash compared by
staleness.

Generated C is passed to the C compiler with `-std=c99`, `-Wno-unknown-pragmas`,
the runtime include directory, user `-I` directories and the binding include
directories.
`--strict-c` adds `-Wall -Wextra -pedantic -Werror`.

To keep IEEE 754 semantics (one rounding per operator), the driver refuses
these user/target options with E409 before invoking the compiler:

`-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`,
`-ffinite-math-only`, `-fassociative-math`, `/fp:fast`.

For GCC and Clang the strict floating-point flag is `-ffp-contract=off`.  A
unit with `pragma(fp(contract))` is compiled with `-ffp-contract=fast`; a unit
with `pragma(fp(reassoc))` additionally gets `-fassociative-math
-fno-signed-zeros -fno-trapping-math`.  MSVC uses `/fp:precise` (no
contraction) and `/fp:contract`; `fp(reassoc)` is E410 there, as are relaxed
modes for a compiler of unknown family.  An unknown compiler family still
builds with a warning recorded in the build report that floating-point
contraction is not controlled.  Layout width failures are E405/E408; a C
compiler rejecting generated C is E405.

## 8. Build report

`--report` (stdout) or `--report=FILE` writes a fixed-order plain-text
report containing the target configuration, compiler identity, C flags,
binding selection and linked set, prelude file SHA-256 hashes, `restrict` and
`simd` mode, target features and extension uses, per-unit embedded files and
`cinclude` headers, relaxed units with their flag sets, and notes/warnings
(for example an uncontrolled floating-point compiler or a thread-binding
fallback).  `report.c` is the single writer; it is intended for build logs and
diagnosing staleness without relying on timestamps or absolute paths.

### SIMD lowering defaults and code generation

The `linux-x86_64` and `linux-aarch64` presets default to
`--simd=vector_size`; `arm32-none` and the host fallback stay `portable`, and
`--simd=portable` selects the portable struct lowering explicitly.  Under
`vector_size`, `vec(T, N)` is the GCC/Clang vector type and `mask(N)` keeps the
portable byte-lane representation.  Float vector `+ - * /`, bitwise operations
and unary `-` lower to native vector operators (integer division/remainder
and shifts stay checked per lane because they can trap); comparisons emit one
native comparison and convert the result to byte mask lanes with
`__builtin_convertvector`; `fma` uses a `target("fma")` helper only when the
target feature list includes `fma`, otherwise it keeps the documented
per-lane multiply-then-add order; `reduce_add` is a fixed balanced tree and
`reduce_add_ordered` the left fold.  Checked vector `load`/`store` perform one
range check for the whole vector and move the lanes with `memcpy`, so no
pointer-alignment or aliasing assumption is made beyond the slice's element
alignment (the compiler lowers the fixed-size copy to one vector load/store).
Unchecked `load_unchecked`/`store_unchecked` are the unsafe counterparts.  The
strict floating-point contract is unchanged: `-ffp-contract=off` and per-lane
operation order are preserved (no reassociation).
