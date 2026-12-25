# Appendix A. CLI, Building, and Tooling

This appendix summarizes the `craft` driver commands, build options, target configurations, diagnostics, and debugging workflow (`spec/modules-and-tooling.md`).

## A.1 Driver Commands

```sh
craft check   FILE.craft...    # Parse, expand, type-check, borrow-check, and check proofs (no C/link)
craft compile FILE.craft...    # Compile unit(s) to FILE.c and FILE.crafti interface
craft build   MAIN.craft       # Compile missing/stale units in import closure, run program checks, and link
craft link    UNIT...       # Link already-compiled units after whole-program checks
craft test    FILE.craft...    # Compile and run `test "name" { ... }` items via std/test
```

Exit codes are fixed:
- `0` — success (no errors, no `deny` lints);
- `1` — one or more compilation/verification errors (or a `deny` lint);
- `2` — CLI usage error or tool I/O failure.

## A.2 Common Options

### Build, Output, and C Compiler

| Option | Effect |
|---|---|
| `-I DIR` | Add a module / embed search directory (repeatable) |
| `--out-dir=DIR` | Directory for `.c`, `.crafti`, and executable outputs |
| `--cc=PATH` | Select the C99 compiler |
| `--cc-flag=FLAG` | Pass an extra flag to the C compiler (repeatable; `CRAFT_CFLAGS` is also read) |
| `--emit-c` | Stop after writing generated C99 |
| `--keep-c` | Retain generated `.c` files after `craft build` |
| `--strict-c` | Compile generated C with strict conformance warning flags |
| `--no-rebuild` | Report stale `.crafti` interfaces (**E404**) instead of rebuilding them |
| `--no-line-directives` | Omit `#line N "file.craft"` directives from generated C |
| `--restrict=on\|off` | Emit C99 `restrict` on parameters (default `on`) |
| `--report[=FILE]` | Write the build report (embedded files, target config, proof statuses) |
| `-j N`, `--jobs N` | Build independent units in parallel (1..256; default 1) |

> **Refused C compiler flags (E409):** `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math`, and `/fp:fast` break IEEE-754 semantics and are always rejected with **E409**. Use unit-level `pragma(fp(contract));` or `pragma(fp(reassoc));` when relaxed floating-point is intentionally desired.

### Target Configuration and Runtime Bindings

Every unit in a program shares one target configuration (recorded in `.crafti` hashes so changing a target flag rebuilds affected units automatically):

| Option | Values / Default | Notes |
|---|---|---|
| `--target=NAME\|FILE` | Host preset (default) | Built-in preset name or path to a `key = value` `.target` file |
| `--freestanding` | flag | Sets hosted=false, OS binding=`none`, `c_mem`=false |
| `--release` | flag | Sets `target.DEBUG = false` |
| `--ptr-bits=N`, `--usize-bits=N`, `--endian=...` | overrides | Override individual target preset fields |
| `--gc-binding=NAME\|none` | `none` | Required for `gc(T)`, `Dyn`, and `pragma(dynamic);` (**E214** if `none`) |
| `--thread-binding=c11\|posix\|single\|PATH` | preset | `single` is the single-threaded fallback |
| `--os-binding=posix\|windows\|stdc\|none\|PATH` | preset | Selecting `none` causes **E214** only at uses of binding-backed items |
| `--math-binding=core-math\|system` | `system` | Hosted default uses system libm; `core-math` selects bundled CORE-MATH for reproducible freestanding results |

A runtime binding is **linked** only when it is both selected and transitively used by reachable code. Selection alone links nothing.

### Compile-Time Budgets and Embedding Sandbox

| Option | Default | Notes |
|---|---|---|
| `--fuel=N` | implementation default | Step budget for compile-time evaluation (**E600**) |
| `--ct-eval-depth=N` | `32` | Maximum nested `meta.eval` depth (**E616**) |
| `--ct-nodes=N` | implementation default | Max syntax nodes emitted by one expansion (**E617**) |
| `--embed-allow=DIR` | none (repeatable) | Extra permitted root directory for `meta.embed` (**E611**) |
| `--embed-max=BYTES` | `16 MiB` | Per-file limit for `meta.embed` (**E613**) |

### Proofs, Lints, and Diagnostics

| Option | Effect |
|---|---|
| `--require=proved\|tested\|assumed` | Verification gate level (default `tested`; fails with **E514** if below) |
| `--judge` | Emit plain-text core file and verify independently with `judge` (**E509**) |
| `--lint NAME=allow\|note\|warn\|deny` | Set a lint level (`implicit_drop`, `unreachable_code`, `unused_scope_result`, `unwaited_child`) |
| `--list-lints` | Print all lints and their default levels |
| `--explain-drops` | List every statically edge-inserted drop and its source location |
| `--json` | Emit machine-readable NDJSON diagnostics to stdout |
| `--demangle` | Read text (stdin or arguments) and demangle `sc_...` C symbols to Craft paths |

## A.3 Debugging Generated C99

Because `craft` emits `#line` directives by default, `gdb` and `lldb` step directly through `.craft` source lines:

```sh
craft build --keep-c --cc-flag=-g main.craft
gdb ./main
```

When reading stack traces or linker messages containing mangled C identifiers (`sc_...`), pipe the output through `craft --demangle`:

```sh
nm ./main | craft --demangle
```

---
[← Chapter 12. Unsafe Code, C Interop, and Dynamic Files](ch12-unsafe-ffi-and-dynamic.md) | [Index](index.md) | [Next: Appendix B. Standard Library Tour →](appendix-b-stdlib-tour.md)
