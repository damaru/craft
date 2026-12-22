# Target files

A target file describes the machine a program is built for. `craft --target`
takes either a preset name (`linux-x86_64`, `linux-aarch64`, `arm32-none`,
resolved under the toolchain's `targets/` directory) or a path containing `/`.
The host is used when no target is named.

## Format

One `key = value` per line. `#` starts a comment, blank lines are ignored, and
CRLF is accepted. Keys are written with `_` in the files under `targets/`;
`-` is accepted in the same position, and every value is applied through
`tcfg_set` (src/sema/tcfg.c), so the file, the options and the hash cannot
drift apart.

## Keys

| Key | Kind | Meaning |
|---|---|---|
| `arch` | text | `x86`, `x86_64`, `arm32`, `aarch64`, `riscv32`, `riscv64`, `wasm32`; anything else is `other` |
| `os` | text | `freestanding`, `linux`, `macos` (`darwin`), `windows`, `freebsd`, `netbsd`, `openbsd` |
| `endian` | text | `little` (default) or `big` |
| `ptr_bits`, `usize_bits` | uint | pointer and `usize` width |
| `hosted`, `debug` | bool | hosted environment; debug information |
| `gc_binding`, `thread_binding`, `os_binding`, `math` | text | a built-in name (`none`, `posix`, `stdc`, `single`) or a path containing `/` naming the binding header |
| `c_setjmp`, `c_stdio`, `c_stdlib`, `c_time`, `c_mem` | bool | C99 facilities the target guarantees |
| `entropy`, `poll_interval_ms` | int, uint | entropy source and polling interval (0 is rejected for the interval) |
| `cflags` | list | extra C compiler flags, appended after `--cc-flag` and `CRAFT_CFLAGS` |
| `link` | list | foreign objects and libraries for the link |
| `simd` | text | `portable` (default) or `vector_size` (Q202) |
| `features` | list | target features the target guarantees (Q202) |
| `c_char_signed` | bool | whether plain `char` is signed |
| `has_c_ssize` | bool | whether `ssize_t` exists |
| `max_align` | uint | largest fundamental alignment |
| `size_<p>`, `align_<p>` | uint | layout of primitive `<p>`: `i16 i32 i64 f32 f64 ptr fnptr usize isize c_char c_short c_int c_long c_longlong c_ssize bool char` |

`i8` is fixed at 1 byte and has no key.

## Presets

| Preset | Machine |
|---|---|
| `linux-x86_64` | LP64, glibc, `gc = boehm`, `thread = posix`, `os = posix`, `math = core-math` |
| `linux-aarch64` | LP64 (AAPCS64), glibc, `gc = boehm`, `thread = posix`, `os = posix`, `math = core-math` |
| `arm32-none` | AAPCS32, freestanding, `gc = none`, `thread = single` |

`arm32-none` sets 32-bit `ptr`/`usize`/`isize`/`fnptr`/`c_long`, 16-bit
`c_short`, and 64-bit `i64`/`f64`/`c_longlong`, which are the AAPCS ILP32
sizes.

## Hash input

The configuration hash is M2's `iface_config_hash`: key-sorted `key=value`
text. M6 contributes only the C-compiler identity (`cc_canon.c`:
`family=`, `macro=` and `version=`, with the compiler path deliberately
excluded), plus the per-unit `fp=` and `restrict=` keys (Q201, Q203).

`linux-x86_64` and `linux-aarch64` select `simd = vector_size`; the
`arm32-none` preset keeps the portable default and `--simd=portable` (or a
target file that omits `simd`) forces the C99 struct lowering for a C compiler
without the vector extension.  A `vector_size` target is a target extension:
it is listed in the build report and rejected with E410 by a C compiler family
other than GCC/Clang.
