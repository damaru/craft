# Lowering SIR to C

This note records the lowering decisions of
[the M6 plan](plans/compiler-m6-emit-build.md) as they stand in the tree, the
C99 conformance checklist every emitter change is held to, and the naming
rules shared by the emitter and the runtime.  Paths are relative to
`compiler/`.

M6b implements the foundations (D4, D6, D7, D8 and the C writer that D1 rests
on).  The SIR walk itself and the pieces of D1, D2, D3 and D5 that need it are
M6c1 work; the status line under each decision says exactly what exists now.

## Decisions

### D1. SIR to C is a goto program

One C function per SIR body.  Locals live at the top of the function and are
all zero-initialised; every basic block that a branch targets becomes a label
`sc_bbN:`, and terminators become `goto`, `if (c) goto A; else goto B;`,
`switch` (one `goto` per case), `return`, or a noreturn trap call.  Locals and
parameters that are never read are silenced with `(void)x;`; a label is
emitted only when it is targeted.  Because SIR has already linearised
evaluation order, match lowering, drops and defers, the C is a straight-line
program and no C evaluation-order question can arise.

The zero-initialiser spelling is not guessed.  `tests/unit/test_lw_zeroinit.c`
compiles five nested-aggregate shapes (struct in struct, array of structs,
union, array of arrays, and a struct whose first member is an aggregate) with
the host `$CC`, and with `gcc` and `clang` when they are installed, using
`-std=c99 -Wall -Wextra -pedantic -Wmissing-braces`, and reports the first
form that produces no diagnostics on every compiler.  On the reference hosts
`{0}` is clean; `{{0}}` trips `-Wmissing-field-initializers`
(`-Wmissing-braces` for the array shapes, `-Wbraced-scalar-init` for the
union), and `{}` is rejected by `-pedantic` before C23.  The emitter uses the
printed form.

C writer: `src/lower/cwriter.h` and `src/lower/cwriter.c` (`Cw`, `CwSec`,
`cw_printf`, `cw_once`, `cw_include`, `cw_line`, `cw_layout_chk`,
`cw_write`).  The SIR walk that uses it is M6c1.

### D2. One adapter header

`src/lower/view.h` is the only header through which `src/lower/*.c` may reach
`sir/sir.h` and `sema/hir.h`; it exposes `lv_` static-inline accessors over the
M3 to M5 types.  Other lowering headers include `sema/types.h`, and
`sir/sir.h` only for prototypes.  Not present yet: M6c1 creates the header
and binds it to the merged SIR and HIR definitions.  Until then the
M6b headers include only `lower/*` and `base/*` headers.

### D3. Monomorphiser

`mono.c` will keep a worklist of instances keyed by (definition id, type
arguments, const arguments, `Inst.cargs`); instance names are static and come
from the mangler.  A generic body is not copied: types are read through
`mono_ty(m, t)`, and a generic body imported in an `.sci` is rebuilt into SIR
from M4's inline HIR.  Post-lowering checks run before any file is written.
Not present yet: M6c1.  The name encoding the monomorphiser will use is
already fixed by D6 below.

### D4. Helpers and traps

Operations C leaves undefined or implementation-defined become
`static inline` helpers, one per (operation, operand types) per unit.  They
are installed through `cw_once` and emitted in the `CW_HELPERS` section, so a
name is emitted at most once even when several sites need it.

Implemented files:

| file | helpers |
|---|---|
| `src/lower/chelp_arith.c` | `chelp_wrap`, `chelp_neg`, `chelp_not` (inline expressions) |
| `src/lower/chelp_div.c` | `div`, `rem` (unsigned interior, sign restored, `MIN / -1` trapped) |
| `src/lower/chelp_shift.c` | `shl`, `shr` (shift count checked, `SC_TRAP_SHIFT`) |
| `src/lower/chelp_cast.c` | `cast` (the §4.8 source/target table; `NULL` when a plain C cast is exact) |
| `src/lower/chelp_f2i.c` | `f2i` (exclusive bounds as doubles, `SC_TRAP_FLOAT_CONV`) |
| `src/lower/chelp_index.c` | `index` (signed/unsigned index against `size_t n`, `sc_trap_bounds`) |

Wrapping `+ - *`, negation and complement are inline expressions, never calls.
They evaluate in the unsigned type of at least 32 bits (`CInt.wide` from
`src/lower/cint.c`), so `int8_t + int8_t` never reaches C's `int` promotion.
The helpers call `sc_trap*` from `safec_trap.h` (included on demand with
`cw_include(w, "safec_trap.h", true)`) and take `(file, line, col)` as their
last three arguments.  The per-unit `static const char sc_H4file[]` that D4
names is an emitter concern and arrives with M6c1.

Naming is D6's `H` component plus a generic argument list, for example
`sc_H3divGP3i32E`, `sc_H3remGP3i32E`, `sc_H3shlGP3i32P3i32E`,
`sc_H4castGP3i32P3u32E`, `sc_H3f2iGP3i32P3f64E`, `sc_H5indexGP3usizeE`.
`demangle` prints these as `div<i32>`, `shl<i32,i32>`, and so on.

### D5. Type lowering table

Each type lowers to a C spelling plus a definition record; tags are
forward-declared and definitions are emitted in by-value dependency order.
The layout half exists: `src/lower/layout.h` (`LayoutModel`, `layout_struct`,
`layout_union`, `layout_enum`, `layout_vec`, `layout_mask`, `layout_array`,
`layout_type`) with the implementations in `layout_model.c`, `layout_struct.c`,
`layout_enum.c`, `layout_vec.c` and `layout_type.c`.  The primitive C
spellings, widths and unsigned equivalents live in the `CInt` table of
`src/lower/cint.c` (`cint_get`).  Emitting the definitions themselves
(`ctype.c`, `ctype_order.c`) is M6c1.  Spellings follow the plan: `bool` from
`<stdbool.h>`, `char` as `uint32_t`, borrows as `T *`, slices and `str` as
`{ptr, len}` structs, arrays as one-member structs, enums as
`{uint8_t tag; union {...} u;}`, unions as C unions, and function pointers as
typedefs.

### D6. Names and linkage

`src/lower/mangle.c` builds every emitted name from a component list, so a
test never needs a `Type`.  `src/lower/mangle.h` is the API and
`src/lower/demangle.c` is the inverse used by `--demangle`.  The grammar is
described under [Naming](#naming) below.

`src/lower/cnames.c` decides C-side escaping: `cname_reserved` and
`cname_escape` test the C99 keywords, the reserved identifiers (`_` followed
by an uppercase letter or `_`, and anything starting `__`), the `sc_` prefix,
and the names that the always-included headers declare.  The header name table
is `src/lower/cnames_std.c` (`cnames_std_always`); a unit's own `cinclude`
names are added to the per-unit `NameSet`.  An escaped identifier becomes
`sc_X` + the original text (`int` → `sc_Xint`, `errno` → `sc_Xerrno`).
Exported `pub extern "C" fn` names are kept and are not escaped.

### D7. Constants

`src/lower/cint.c` (`cint_lit`) spells integers with the right C type and
suffix, and writes every signed minimum as `(-MAX - 1)` because the magnitude
alone is out of range for its own type.  `src/lower/cfloat.c` (`cfloat_lit`)
emits `%a` hexadecimal literals, appends `f` for `f32`, and uses `INFINITY`,
`-INFINITY` and `NAN`.  `src/lower/cstr.c` (`cstr_bytes`) emits a C string
literal: printable bytes are copied, `"` and `\` are escaped, `?` is escaped
so no trigraph can form, and every other byte becomes `\xHH`; when the next
byte is also a hex digit the literal is split (`"\x01" "2"`) so the escape
cannot swallow it.  The literal carries its own trailing NUL, and the caller
appends a NUL when it initialises a sized array.  This is a literal rather
than the `{0x68, 0x69, 0}` initialiser list written in the plan's D7 text; the
tests of `test_lw_cconst.c` pin the bytes through `memcmp`.

Aggregate initialisers with designated members are M6c1.

### D8. Layout model and checks

`src/lower/layout.h` holds `LayoutModel` (built by `layout_model_from` from
M2's `TargetCfg`) and the struct/union/enum/array/vector rules, including the
packed and `align(N)` attributes.  `layout_type` runs over M3's
`LayoutTypeOps` (`sema/layout_ops.h`); M2's interpreter and the emitter share
it.

Every layout claim is registered with `cw_layout_chk` as a
`LayoutChk {id, kind, c_expr, expect, what}` (`kind` is `LC_WIDTH`,
`LC_SIZE`, `LC_ALIGN` or `LC_OFFSET`).  `cw_write` prints the table in the
`CW_CHECKS` section as

```c
typedef char sc_layout_chk_0[(<c_expr> == <expect>) ? 1 : -1];
```

so the identifier `sc_layout_chk_N` appears in the C compiler's diagnostic
when a claim fails.  `cw_checks` exposes the list for the `.sci` writer.
Mapping that diagnostic back to E405/E408 (`lchk_classify`) is M6d1.

## C99 conformance checklist

Every helper and every emitter change is checked against this list; the
relevant M6b test is named where one exists.

1. No C signed overflow.  Wrapping arithmetic goes through the unsigned type
   of at least 32 bits (`chelp_wrap`, `chelp_neg`, `chelp_not`).
2. Division, remainder and shifts only through the checked helpers
   (`chelp_div`, `chelp_shift`); `as` only through the tested `cast` table;
   never a bare C cast where the value can be out of range.
3. Signed minimum literals are `(-MAX - 1)`; 64-bit unsigned literals carry
   `ull` (`cint_lit`, `test_lw_cconst.c`).
4. Generated expressions are fully parenthesised and a discarded expression
   is cast to `void`.
5. Emit only reachable functions, used locals and targeted labels; never let a
   non-void function fall off its end; `SC_NORETURN` marks trap calls.
6. Foreign prototypes only for names no header declares; no POSIX header
   unless the unit names it; `restrict` is never emitted.
7. Zero-length arrays and empty structs become one-byte structs; no empty
   initialiser `{}`; no VLA except the `argv` copy; no `typeof`, statement
   expressions or non-C99 designated array initialisers.  The zero-init test
   also shows that `{}` is rejected by `-pedantic` before C23.
8. External names stay within the toolchains' limits; C99 guarantees only 31
   significant characters, so the interface records the limit it observed.
9. `main` copies `argv`; it does not cast it.

`test_lw_zeroinit.c` additionally pins the D1 zero-initialiser spelling, and
`test_lw_cwriter.c` pins section order, include dedupe and `#line` changes.

## Naming

### Mangler

`src/lower/mangle.c`, declared in `src/lower/mangle.h`.  An encoding is a
sequence of tagged components, and `mg_finish` prefixes `sc_`:

- `U<len><text>` — one path component of the unit.  `/` and `.` are
  separators, and `-` is written `_2d`, so `geom/shapes.sc` gives
  `sc_U4geomU6shapesU2sc`.  `<len>` counts the encoded text, not the source
  text.
- `F`, `T`, `M`, `H` followed by `<len><text>` — a function, type, method or
  helper identifier (`mg_comp`, `mg_helper`).
- `G` … `E` — the generic argument list (`mg_gen_begin`/`mg_gen_end`).
- `P<len><name>` — a primitive or builtin type argument (`mg_arg_prim`):
  `i32`, `u8`, `usize`, `f64`, `c_long`, …
- `<mangled type without sc_>` — a type argument that is itself a mangled
  name (`mg_arg_type`).
- `C<unsigned decimal>` and `Cn<unsigned decimal>` — a positive and a
  negative const argument (`mg_arg_const`).

The reserved helper kind is `H`, which cannot collide with user entities or
with libsafec's lower-case runtime names.  `demangle` reverses the encoding
into `unit.Type.method<args>`, and helper names into `div<i32>` style.

### Helper names

A helper is `sc_` + `H` + the operation name + `G` + operand type components
+ `E`:

| helper | shape | example |
|---|---|---|
| division | `H3divG<P type>E` | `sc_H3divGP3i32E(a, b, file, line, col)` |
| remainder | `H3remG<P type>E` | `sc_H3remGP3i32E` |
| left shift | `H3shlG<P val><P cnt>E` | `sc_H3shlGP3i32P3i32E` |
| right shift | `H3shrG<P val><P cnt>E` | `sc_H3shrGP3i32P3i32E` |
| conversion | `H4castG<P from><P to>E` | `sc_H4castGP3i32P3u32E` |
| float to int | `H3f2iG<P to><P float>E` | `sc_H3f2iGP3i32P3f64E` |
| bounds index | `H5indexG<P idx>E` | `sc_H5indexGP3usizeE` |

The operation text is the literal passed to `mg_helper` in the corresponding
`chelp_*.c`, so the table and the code cannot drift silently: the type-level
name test (`test_lw_mangle.c`) rebuilds each of these names from the mangler
API.

### Escaping and the `sc_` prefix

All emitted external names start with `sc_`.  `cnames_escape` adds `sc_X` to a
source identifier that collides with a keyword, a reserved identifier, the
`sc_` prefix itself, or a name declared by the always-included headers
(`cnames_std.c`) or reported by a unit's `cinclude`.  Layout checks use the
fixed `sc_layout_chk_<N>` spelling so `ccerr` can find them in compiler text.

## Writer order

`cw_write` emits the `#pragma STDC FP_CONTRACT OFF` line first, then the
sections in `CwSec` order: includes, layout checks, forward type
declarations, type definitions, helpers, foreign declarations, prototypes,
data, functions.  Includes and layout checks are generated from their tables
at write time; the other sections hold pre-rendered text.  `cw_include` keeps
the first spelling and order, and `cw_line` emits `#line N "path"` only when
the mapped source position changes (and not at all under
`--no-line-directives`).
