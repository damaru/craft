# The SafeC prelude (M4p)

`compiler/prelude/*.sc` is the prelude: nine real SafeC units, parsed and
resolved like any other unit, loaded first by `prelude_load` and marked
compiler-provided. Because they are compiler-provided, a bodiless `fn` is a
legal intrinsic declaration with a normative signature (language §3.1, §13.1,
Q147); in a user unit the same text is E116.

The prelude scope of every unit is the union of the nine units' `pub`
declarations (Q86). Every name below is a *prelude name*: no user item may be
declared with it (E209). Three things are deliberately not prelude names:

- a **method or associated function** (`Option.ok_or`, `gc.new`,
  `u32.checked_add`): it is reached through its type, so it may reuse a prelude
  name and the same method name may be declared for several types (§13.1 Q181);
- **enum variants** declared inside a prelude enum (`Some`, `None`, `Ok`, `Err`):
  they are in scope unqualified as well (§4.3c Q78), but they belong to their
  enum's file;
- everything in **`c99.sc`**: §13.1's last bullet says the C99 library table
  brings no name into scope. It only checks declarations and selects headers,
  so its `free` entry never clashes with the builtin `free`, and none of its
  items is `pub`.

No prelude name is declared in two files. `tests/unit/test_prelude.c` reads the
text of every unit, fails on a name that appears in two of them, and checks the
union against the §13.1 builtin table; `tools/check_prelude.sh` (P09) keeps the
generated units reproducible and every unit parseable.

## The file split

The split is decisions R3-3 of the M4 plan, and it is what keeps the trusted
base reviewable: the laws live in one generated file, and each unit answers one
part of the spec.

| Unit | Role | Spec |
|---|---|---|
| `core.sc` | the compiler-known types, the compiler-known requirements, the `Option`/`Result` conversions, the compile-time builtins | §4.3c, §9.8, §3.5, Q205, Q142 |
| `reqs.sc` | the requirements that state no law, and the headless forwarding `Iterator` satisfaction | §7.1, §4.3, §7.2, §8.5 |
| `builtins.sc` | every row of the builtin function table as an intrinsic | §13.1 |
| `ints.sc` | the integer method table and the primitive comparison bound functions (**generated**) | §13.1 Q179, §13.2 Q140 |
| `floats.sc` | the float comparison satisfactions and the float methods | generics.md §4, Q94, Q183 |
| `cmp.sc` | content equality and order for `str`, slices, arrays, tuples, `Option`, `Result` | generics.md §4, Q140 |
| `index.sc` | the `Index`/`IndexRef`/`IndexMut`/`IndexSet` satisfactions | §7.1 |
| `laws.sc` | `Eq`, `Ord`, every satisfaction with a law line, the B.9 arithmetic entries (**generated from `tools/laws.tab`**) | rules.md B.9, generics.md §4 |
| `c99.sc` | the C99 library table (declares no prelude name) | §13.3 |

A law-bearing item is in `laws.sc` and nowhere else (rules.md B.9 read
literally, decision R3-3). `ints.sc` therefore declares only the intrinsic
bound functions `T_equals`, `T_lt`, `T_le`, and `laws.sc` binds them in the
`Eq`/`Ord` satisfactions. `tools/gen_laws.sh` emits `laws.sc` from
`tools/laws.tab`; M7 changes a mode or adds a proof by editing the table and
regenerating, never by editing the `.sc` file.

## Inventory

"Spec row" is the section or question the declaration comes from. The unit
column is the one file that declares the name.

### `core.sc`

| Name(s) | Kind | Spec row |
|---|---|---|
| `Option`, `Result`, `Some`, `None`, `Ok`, `Err` | enum and variants | §4.3c (Q78), §13.1 "prelude variants" |
| `Held` | struct, compiler-known (no fields) | Q205, generics.md §2 |
| `Task`, `Cancelled` | structs, compiler-known | §13.1 (Q142), concurrency.md §2 |
| `Copy`, `Zeroable`, `Integer`, `Send`, `Sync`, `AtomicValue` | requirements, no operations | §9.8, §6.1, generics.md §4, concurrency.md §3, atomic.md §4 |
| `Drop` | requirement with `drop` | §9.8 (Q75) |
| `ErrFrom` | requirement with `from_err` | errors.md §2.2 (Q126) |
| `Hash` | requirement, operations owned by `std/hash` | §13.1 prelude names (Q175) |
| `token` | struct, compile-time only | §3.5 |
| `error`, `eval`, `file`, `line` | compile-time builtins | §3.1, §3.5 |
| `Option.ok_or`, `Result.ok` | methods (not prelude names) | §4.3c (Q78) |
| `Task.join`, `Task.cancel` | methods (not prelude names) | §13.1 (Q142) |

### `reqs.sc`

| Name(s) | Kind | Spec row |
|---|---|---|
| `PartialEq`, `PartialOrd` | requirements | generics.md §4 (Q94, Q140) |
| `Add`, `Sub`, `Mul`, `Div`, `Rem` | requirements, one operation each | §7.1, generics.md §4 |
| `Index`, `IndexRef`, `IndexMut`, `IndexSet` | requirements | §7.1, rules.md B.7 |
| `AsSlice`, `AsSliceMut`, `AsStr` | range-index view requirements | §4.3 (Q139) |
| `Deref`, `DerefMut` | smart-pointer requirements | §7.2 (Q155) |
| `Iterator`, `IntoIter` | iteration requirements | §8.5 (Q85) |
| `iter_mut_next` | bound function of the forwarding `Iterator(mut(a, I), T)` satisfaction | §8.5 (Q185) |

### `builtins.sc`

Every row of §13.1 as an intrinsic; the section named with each row defines its
behaviour.

| Name | Spec row |
|---|---|
| `box` | §13.1, §11.2 |
| `box_zeroed` | §13.1, §11.2 (needs `Zeroable(T)`, §6.1) |
| `try_box` | §13.1, §11.2 |
| `try_box_zeroed` | §13.1, §11.2 |
| `free` | §13.1, §10.3, §11.4 |
| `raw_ptr` | §13.1 |
| `drop` | §13.1, §9.8, §10.3 |
| `swap` | §13.1 |
| `replace` | §13.1 (Q78) |
| `take` | §13.1, §4.3c (Q78) |
| `unbox` | §13.1, generics.md §6 |
| `volatile_read` | §13.1, §12.3 |
| `volatile_write` | §13.1, §12.3 |
| `trap` | §13.1, §14.4 (Q160) |
| `unreachable` | §13.1, §14.4 |
| `sleep` | §13.1, concurrency.md §2 (Q142) |
| `checkpoint` | §13.1, concurrency.md §2 (Q142) |
| `get_unchecked` | §13.1, §4.3 |
| `get_unchecked_mut` | §13.1, §4.3 |
| `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box` | methods of `gc` (not prelude names); §13.1, §11.4 (Q166) |

`.len` is a field of slices, arrays and `str`, not a name, so it is not
declared anywhere (§13.1).

### `ints.sc` (generated)

For each integer type below, `T_equals`, `T_lt`, `T_le`: the intrinsic bound
functions of the primitive `PartialEq`/`PartialOrd` satisfactions (generics.md
§4, Q140).  Each integer type also has `T_add`, `T_sub`, `T_mul`, `T_div`,
`T_rem`, the bound functions of its `Add`/`Sub`/`Mul`/`Div`/`Rem`
satisfactions (generics.md §4, §7.1); `char` and `bool` have no arithmetic
satisfaction (language §7.1).

| Type | Names | Spec row |
|---|---|---|
| `i8` | `i8_equals`, `i8_lt`, `i8_le` | §13.1, §13.2 |
| `i16` | `i16_equals`, `i16_lt`, `i16_le` | §13.1, §13.2 |
| `i32` | `i32_equals`, `i32_lt`, `i32_le` | §13.1, §13.2 |
| `i64` | `i64_equals`, `i64_lt`, `i64_le` | §13.1, §13.2 |
| `isize` | `isize_equals`, `isize_lt`, `isize_le` | §13.1, §13.2 |
| `u8` | `u8_equals`, `u8_lt`, `u8_le` | §13.1, §13.2 |
| `u16` | `u16_equals`, `u16_lt`, `u16_le` | §13.1, §13.2 |
| `u32` | `u32_equals`, `u32_lt`, `u32_le` | §13.1, §13.2 |
| `u64` | `u64_equals`, `u64_lt`, `u64_le` | §13.1, §13.2 |
| `usize` | `usize_equals`, `usize_lt`, `usize_le` | §13.1, §13.2 |
| `c_char` | `c_char_equals`, `c_char_lt`, `c_char_le` | §13.2 (Q66) |
| `c_schar` | `c_schar_equals`, `c_schar_lt`, `c_schar_le` | §13.2 (Q66) |
| `c_uchar` | `c_uchar_equals`, `c_uchar_lt`, `c_uchar_le` | §13.2 (Q66) |
| `c_short` | `c_short_equals`, `c_short_lt`, `c_short_le` | §13.2 (Q66) |
| `c_ushort` | `c_ushort_equals`, `c_ushort_lt`, `c_ushort_le` | §13.2 (Q66) |
| `c_int` | `c_int_equals`, `c_int_lt`, `c_int_le` | §13.2 (Q66) |
| `c_uint` | `c_uint_equals`, `c_uint_lt`, `c_uint_le` | §13.2 (Q66) |
| `c_long` | `c_long_equals`, `c_long_lt`, `c_long_le` | §13.2 (Q66) |
| `c_ulong` | `c_ulong_equals`, `c_ulong_lt`, `c_ulong_le` | §13.2 (Q66) |
| `c_longlong` | `c_longlong_equals`, `c_longlong_lt`, `c_longlong_le` | §13.2 (Q66) |
| `c_ulonglong` | `c_ulonglong_equals`, `c_ulonglong_lt`, `c_ulonglong_le` | §13.2 (Q66) |
| `c_ssize` | `c_ssize_equals`, `c_ssize_lt`, `c_ssize_le` | §13.2 (Q66) |
| `char` | `char_equals`, `char_lt`, `char_le` | §4.1, generics.md §4 |
| `bool` | `bool_equals` (no ordering, no `PartialOrd`) | §7.1 (Q191, decision R3-5) |

The Q179 method table (`checked_add`, `saturating_*`, `wrapping_*`, `abs`,
`pow`, `to_le`, `min_value`, `checked_from`, …) belongs to this unit too, one
declaration per type, and is currently emitted commented out: see "Blocked
text" below.

### `floats.sc`

| Name(s) | Kind | Spec row |
|---|---|---|
| `f32_equals`, `f32_lt`, `f32_le` | bound functions of the `PartialEq`/`PartialOrd` satisfactions | generics.md §4 (Q94) |
| `f32_add`, `f32_sub`, `f32_mul`, `f32_div` | bound functions of the `Add`/`Sub`/`Mul`/`Div` satisfactions | generics.md §4, §7.1 |
| `f64_equals`, `f64_lt`, `f64_le` | the same | generics.md §4 (Q94) |
| `f64_add`, `f64_sub`, `f64_mul`, `f64_div` | the same | generics.md §4, §7.1 |
| `f32.max`, `f32.min`, `f32.total_lt`, `f64.max`, `f64.min`, `f64.total_lt` | methods (not prelude names), currently blocked | Q94, Q183 |

Floats never satisfy `Eq` or `Ord`: `reflexive` fails for NaN. They appear in no
`laws.sc` satisfaction.  They satisfy no `Rem` either: `%` is defined for
integers only (language §7.1).

### `cmp.sc`

| Name(s) | Kind | Spec row |
|---|---|---|
| `str_equals`, `str_lt`, `str_le` | bound functions of `PartialEq(str)`/`PartialOrd(str)` | generics.md §4, §4.4 |
| `slice_equals/lt/le`, `array_equals/lt/le`, `tuple*_equals/lt`, `option_equals/lt/le`, `result_equals/lt/le` | the generic bound functions and their satisfactions, currently blocked | generics.md §4, Q140 |

The tuple satisfactions exist for arities **2 to 8** (open question 9). That
range is a plan decision shared with `tools/laws.tab` (M7), and it is the only
place either side may change it.

### `index.sc`

No name is declared yet: every satisfaction here is generic in `T`, `K` or `n`,
and all of them are blocked (see below).

| Satisfaction group | Spec row |
|---|---|
| `[n]T`: `Index`, `IndexRef`, `IndexMut`, `IndexSet` | §7.1 |
| `slice(a, T)`: `Index`, `IndexRef` | §7.1 |
| `slice_mut(a, T)`: all four | §7.1 |
| `str(a)`: `Index`, `IndexRef` (`u8` values) | §7.1 |

### `laws.sc` (generated)

| Name(s) | Kind | Spec row |
|---|---|---|
| `Eq` | requirement with `reflexive`, `symmetric`, `transitive` | generics.md §4, rules.md B.3 |
| `Ord` | requirement with `irreflexive`, `transitive`, `le_total`, `lt_equals` | generics.md §4, rules.md B.3 |
| `Eq`/`Ord` satisfactions for every integer type of §13.2, `char`, and `Eq(bool)` | satisfactions; no bound functions of their own | generics.md §4, §4.1 |
| generic `Eq`/`Ord` for `str`, slices, arrays, tuples (2–8), `Option`, `Result` | satisfactions, currently blocked | generics.md §4 |
| `add_zero_*`, `add_zero_right_*`, `add_comm_*`, `mul_one_*`, `mul_one_right_*`, `mul_comm_*` at every integer width | free laws on primitive arithmetic, currently blocked | rules.md B.9 (decision R5-11) |

Each satisfaction lines only the laws its requirement has. A mode is
`by test(all())` when the domain is at most 2^20 values and `by assume("…")`
with the spec section otherwise; a `c_*` type is always `assume` because its
width is the target's (§13.2). The mode is per row of `tools/laws.tab`.

### `c99.sc`

Declares `FILE` and the `<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<math.h>` and
`<ctype.h>` functions of §13.3 as foreign declarations, each with the header it
comes from. None is `pub`: the C99 table brings no name into scope (§13.1).

## Blocked canonical text

Three front-end gaps keep some canonical text commented out, each with a
`BLOCKED(…)` marker that names the owner. The comment is the reviewed text; the
unblocking change is the marker, not a rewrite.

| Marker | What is blocked | Owner |
|---|---|---|
| `BLOCKED(M2-methods)` | the Q179 integer method table (`ints.sc`), and the float `max`/`min`/`total_lt` (`floats.sc`): one method name may be declared for one type only, E201 | M2 (method names in the unit scope) |
| `BLOCKED(M2-satgen)` | every generic satisfaction (`cmp.sc`, `index.sc`, and the generic half of `laws.sc`): a satisfaction's own compile-time parameters are not in scope for its argument list, E200 | M2g (HIR payloads) |
| blocked law lines | requirement laws with a curried proposition `(P) -> Q`, and every satisfaction or free law that lines them: `prop_expr = expr` (grammar §2.9) has no spelling for the implication of rules.md B.1 | M1/M2 (law propositions) |

`gen_ints.sh` reads `TABLE` from the environment, default `blocked`. The
committed `ints.sc` is the default output; `tools/check_prelude.sh` diffs
against it without setting `TABLE`.

## Checking

```
sh tools/check_prelude.sh                                       # from compiler/
make -C compiler test-unit ONLY=test_prelude                    # names and duplicates
make -C compiler test-unit ONLY=test_prelude_fresh              # this file is fresh
```

`check_prelude.sh` regenerates `ints.sc` and `laws.sc` and diffs them against
the committed files, then parses every unit with
`safec --compiler-unit --parse-only` (the flag is required: a bodiless `fn` is
an intrinsic only in a compiler-provided unit). It skips the parse step with a
message when `build/safec` does not exist and still checks the generators.
