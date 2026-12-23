# The native slice C emitter: design

Status: **implemented through n22** (see `docs/plans/compiler-native-slice.md`). Zero of the four
gates (G0 hello world, G1 fizzbuzz, G2 printf, G3 ci) have been reached yet: `n05` (item emission),
`n06` (the `safec build` driver) and `n07` (the `tests/native` area) remain.

This note explains **how the emitter works**, so that a later task can extend it without
re-deriving the design, and so a reader can judge where the emitted C is trustworthy.

Related: `docs/design/backends.md` (why the emitter is a backend), `docs/plans/compiler-native-slice.md`
(what it must do), `docs/lowering.md` (the M6b foundations it builds on).

## 1. Position in the pipeline

```
.sc source
  |  M1 parser            -> AST
  |  M2 resolver          -> HIR with resolved names (.sci interfaces for imports)
  |  M3 type checker      -> typed HIR, sugar eliminated
  v
typed HIR  --(this emitter)-->  C source  --(cc)-->  object  --(ld + libsafec.a)-->  binary
```

The emitter never sees the AST, never re-implements typing, and never includes `sema/hir.h`.
Its entire view of the checked program is `src/lower/view.h`.

## 2. Module layout and ownership

| File | Owns | Reads |
|---|---|---|
| `view.{h,c}` | the read-only `lv_*` projection of typed HIR | `sema/hir.h` (only here) |
| `ctype.{h,c}` | Craft type → C spelling and layout assertions | `view.h`, `sema/types.h`, `layout*.c` |
| `emit.h` | `EmitCx` and the emitter entry points | `view.h`, `ctype.h`, `cwriter.h` |
| `emit_expr.c` | expressions | `emit.h`, `cconst.h`, `chelp*.c` |
| `emit_stmt.c` | statements, blocks, block values | `emit.h` |
| `emit_flow.c` | `if`, `while`, `for`, `break`/`continue` | `emit.h` |
| `emit_match.c` | `match` lowering | `emit.h`, `pat_int.h` (shape only) |
| `emit_type.c` | aggregate definitions, struct literals, field and variant access | `emit.h`, `ctype.h` |
| `emit_foreign.c` | `extern "C"` prototypes, variadic calls | `emit.h`, `view.h` |
| `emit_cinclude.c` | `#include` emission and c99 table visibility | `emit.h`, `sema/cinclude.h` |
| `cmd_build.c` | the `safec build` driver step | all of the above, `ccrun.c`, `paths.c` |

Two rules keep this maintainable:

1. **`view.h` is the only file that may include `sema/hir.h`.** Every other emitter file includes
   `emit.h`. If a task needs a new field of the HIR, it adds an `lv_*` accessor, not an `#include`.
2. **`ctype.h` is the only file that decides C spellings.** No emitter file hard-codes `"int32_t"`
   or `"sc_str"`.

## 3. The `EmitCx`

```c
typedef struct EmitCx {
    Cw *w;                       /* the M6b writer: sections, #line, cw_once  */
    Tc *tc;                      /* type/name access for the checking layers  */
    const HirUnit *u;            /* the unit being emitted                    */
    const HirDef *fn;            /* the function whose body is being emitted  */
    int indent;                  /* 2 spaces per level                        */
    const HirExpr *tail;         /* reserved for tail contexts                */
    Sym *nsym; unsigned char *nkind; const char **nname;   /* def -> C name */
    uint32_t nnames, capnames;
    Arena *arena;                /* scratch for emitted text                  */
    TyCtx *tctx;                 /* layout and ADT metadata                   */
    const LayoutModel *model;    /* sizes/alignments, from cw_model           */
    const TargetCfg *tcfg;
    Mangler *mg;                 /* sc_ symbol names                          */
    Sb *out;                     /* text sink for expression-position output  */
} EmitCx;
```

Everything is per-unit. `EmitCx` has no globals, no static state and no ordering assumptions beyond
"one unit at a time", which is what lets two units be emitted in either order and keeps output
deterministic.

## 4. Naming

C names are derived from interned `Sym` text, never from the Craft path, so a rename in the source
changes names but a reorganisation of `include`s does not:

| Def kind | Pattern | Example |
|---|---|---|
| parameter | `p_<text>` | `p_n` |
| local | `l_<text>` | `l_total` |
| top-level const/var | `g_<text>` | `g_LIMIT` |
| function | the mangler | `sc_U4mainU2scF4main` |
| type (ADT) | `mg_comp(MK_TYPE, …)` | `sc_U1tU2scT5Point` |
| anything else | `d_<text>` | `d_x` |

Names are cached per `(Sym, DefKind)` in `EmitCx`, with `_2`, `_3` appended on a genuine clash.
Because `Sym` is interned *by spelling*, two shadowed locals with the same spelling share a C name and
rely on C block scoping — correct, and worth knowing when reading emitted output.

## 5. Types: `ctype.c`

`ctype_of` produces a **type-id** (`int32_t`, `sc_str`, `sc_U…Point`); `ctype_of_decl` produces a
**declarator** with the name in the right place. That split is why arrays and function pointers work:
C's declarator syntax puts the name inside the brackets.

```c
ctype_of(w, ty)                    -> "int32_t [4]"       /* type-id position  */
ctype_of_decl(w, ty, "a")          -> "int32_t a[4]"      /* declarator        */
ctype_of_decl(w, ty, "p")          -> "int32_t (*p)(int32_t, double)"
```

Mapping choices worth remembering:

| Craft | C | Why |
|---|---|---|
| `char` | `uint32_t` | §4.4: a Unicode scalar, distinct from C `char` |
| `ref`/`mut` | `T *` | no added `const`: adding it would reject programs M3 accepts |
| `own`/`gc` | `T *` | the slice does not enforce ownership; libsafec does the checking |
| `str` | `sc_str` | fat `{const char *ptr; size_t len}`, identical to `layout_type`'s `LK_STR` |
| `[N]T` | `T name[N]` | declarator position |
| `fn(A)->R` | `R (*name)(A)` | declarator position |
| tuple | inline `struct { … }`, or `sc_tuple_<n>_<suffix>` when a name is needed | C has no tuple type |
| ADT | mangled tag | one tag per Craft type, shared across units |
| slice | `sc_slice_<suffix>` typedef, emitted once via `cw_once` | keeps declarators readable |
| `vec`/`mask` | **deferred** — `ctype_of` returns NULL | the target's SIMD state is not reachable through `Cw` yet |

## 6. Expressions and statements

`emit_expr` writes an expression into `cx->w`. It handles literals (through `cconst.h`, so signed
minima and `%a` floats are already right), locals, parameters, functions, unary and binary operators,
casts, comparisons, short-circuit `&&`/`||`, and calls (direct and through a function value).

Arithmetic is **checked where the spec requires it** by calling the M6b helper emitters, not by writing
new C:

- `+ - *` → `chelp_wrap` (wrapping in a wide unsigned type, cast back)
- `/ %` → `chelp_div` (zero-divisor and `MIN / -1` traps)
- shifts → `chelp_shift` (out-of-range count traps, arithmetic right shift defined)
- narrowing and `char` casts → `chelp_cast_int` (range traps)
- `f64 → int` → `chelp_f2i`

`emit_stmt` handles expression statements, `let`/`const` declarations (with `ctype_of_decl` and, for
`const`, a C `const`), assignment including compound forms, `return`, and nested blocks.

### Block values

A block used as a value is emitted through

```c
bool emit_block_value(EmitCx *cx, const HirBlock *b, const char *target);
```

which writes `{ <statements> target = <tail>; }`. The tail is evaluated **exactly once**, in the
right scope, with `break`/`continue` inside it still binding to the enclosing loop. This is why the
emitter never materialises a block into a C expression: C has no block expressions, and faking them
with a comma expression breaks `break` and short-circuit evaluation.

### Unsupported constructs

`emit_unsupported` emits BOTH a comment and a runtime trap:

```c
/* E600-slice: match not lowered here yet */
(sc_trap(__FILE__, __LINE__, 0, SC_TRAP_UNREACHABLE), 0)
```

A construct the emitter cannot lower therefore **fails loudly**, at build time if it is in a
constant, otherwise at run time with a trap naming the file. Silence would be worse: a missing
rewrite that compiles to the wrong thing is exactly the class of bug the slice exists to find.

## 7. Control flow and `match`

`emit_flow.c` lowers `if` in both positions (statement, and value via `emit_block_value` on each
branch), `while`, and both `for` shapes. The C-style `for` has **no step slot in HIR**, so the emitter
documents what it does with the given shape rather than inventing a step.

`emit_match.c` lowers `match` to a scrutinee temporary plus a chain of labelled arms:

```c
{ T scrut = <expr>;
  if (<arm0 pattern>) { if (<guard>) { <body0>; goto merge; } }
  else if (<arm1 pattern>) { ... }
  default: sc_trap(..., SC_TRAP_UNREACHABLE);
 merge: ; }
```

An enum scrutinee switches on its discriminant field, integer and char scrutinees test computed
values (ranges as two comparisons), bools test `true`/`false`. A guarded arm tests the guard inside
the arm so a false guard falls through to the next arm. `_`/`default` is emitted last and never
tested — the type checker has already proved exhaustiveness, so reaching it is a compiler bug and the
`SC_TRAP_UNREACHABLE` says so.

## 8. Aggregates

`emit_type_defs` collects every ADT reachable from the unit's items, walks **by-value** dependencies
(arrays and tuples are transparent, pointers/`ref`/`own`/`gc`/slices/function types stop the walk),
emits forward `typedef struct <tag> <tag>;` for all of them, then the definitions in DFS postorder so
a contained type precedes its container. A by-value cycle is reported (`E600-slice`) rather than
producing invalid C.

Shapes:

```c
typedef struct sc_…Point sc_…Point;
typedef struct sc_…Point { int32_t x; int32_t y; } sc_…Point;

typedef enum sc_…Color { Color_Red, Color_Green } sc_…Color;          /* payloadless */

typedef struct sc_…Shape {                                          /* payload enum   */
    uint8_t tag;
    union { int32_t Circle; struct { double w; double h; } Rect; } payload;
} sc_…Shape;
```

Layout assertions are emitted alongside, one per aggregate and per field:

```c
typedef char sc_layout_chk_4[(sizeof(sc_…Point) == 8) ? 1 : -1];
typedef char sc_layout_chk_6[(offsetof(sc_…Point, y) == 4) ? 1 : -1];
```

so a disagreement between `layout_type`/`layout_enum` and the C compiler is a **compile error in the
generated file**, not a wrong answer at run time. Bare C `enum`s deliberately get no size assertion:
a portable C `enum` is `int`-width, while `layout_enum` models the tag by variant count.

## 9. Foreign declarations and `cinclude`

The four declaration sources of `spec/language.md` §13.3 (Q65) are kept strictly separate:

| Source | What the emitter does |
|---|---|
| 1. `cinclude` of a header the toolchain provides | emits `#include`, **no prototype** |
| 2. `cinclude` of a system header | emits `#include`, **no prototype** |
| 3. the program's own `extern "C"` / bodiless `unsafe fn` | emits the C prototype |
| 4. Craft declarations | emits normally |

Re-emitting a prototype for sources 1/2 is exactly what Q65 forbids, because a translated `struct
FILE` would then disagree with the one from `stdio.h`. `emit_foreign_protos` distinguishes source 3
from 1/2 by unit: a def whose unit is compiler-provided or lives in the std directory came from the
prelude's `c99.sc`, everything else is the user's own declaration.

Variadic calls insert C's default promotions explicitly, with a comment in the generated C:

| Craft argument | cast |
|---|---|
| `bool`, `i8`, `i16`, `u8`, `u16`, `c_char`, `c_schar`, `c_uchar`, `c_short`, `c_ushort` | `(int)` |
| `f32` | `(double)` |
| everything else | none |

`emit_cinclude.c` emits `cw_include(name, bare)` in **call order** (deduped by the writer), and makes
the header's Craft-visible names reachable only through the `use` alias (Q86) by scanning the
`c99.sc` module's unit scope for each declaration's `// header:` comment. A `cinclude` of a header
outside the nine supported ones is a hard `E600-slice` failure.

`str` crosses the boundary at the call site (n24). A `str` argument to a foreign
`ptr (const) c_char` parameter, fixed or variadic, is emitted as `sc_cstr(<expr>)`;
a foreign call returning `ptr (const) c_char` whose result is used as `str` is
coerced by the checker (`CO_STR_FROM_C`) and emitted as `sc_str_from_c(<call>)`.
The argument conversion is keyed on the declared parameter type, never on the
callee name, and a string literal with a NUL or a non-printable byte becomes a
`CW_HELPERS` byte array with an explicit length (`sc_str_lit`) so the bytes survive.

## 10. Determinism

Requirement 10's spirit applies from the start:

- no timestamps, no absolute paths, no random ids in emitted text;
- section order is fixed by `CwSec`;
- include order is call order, and duplicates are dropped;
- aggregate definitions come out in dependency order, which is deterministic for a given unit;
- names derive from interned spellings, so re-emitting the same source yields byte-identical C, which
  is what makes `tests/native/golden/` possible.

## 11. What is deliberately absent

| Absent | Owner | Consequence here |
|---|---|---|
| borrow checking (loans, moves, drops) | M5 | a moved value can still be used; programs run under ASan/UBSan to find it |
| generics | M4 | `E600-slice`, never silent misbehaviour |
| SIR | M5 | the slice is the reference lowering until then |
| full `cinclude` | M2f | nine whitelisted headers only |
| `vec`/`mask` | M6d | `ctype_of` returns NULL; callers emit `E600-slice` |
| `HS_FOR` desugaring | M5 | the loop is emitted in its HIR shape |

## 12. Extending it

Adding a construct is four small steps, and the order matters:

1. add an `lv_*` accessor if the HIR field is not reachable through `view.h`;
2. add a `ctype_of`/`ctype_of_decl` case if the construct has a type that is not spellable yet;
3. add the `emit_*` case, using existing `chelp_*` helpers rather than writing new C text for a
   check the runtime already provides;
4. add a case to the relevant `tests/unit/test_lw_emit*.c` asserting the **exact emitted text**, and a
   `tests/native/` case asserting the **behaviour** of the built program.

A construct that is not implemented must call `emit_unsupported`, not approximate.
