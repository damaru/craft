# std/dyn: the `Dyn` dynamic value, `DynList`, `DynMap`, `DynFn`, `HostObj`

- **Date:** 2026-12-05
- **Status:** Specified-anchor. Anchor governs; additions marked **(new)**.
- **Tier:** 2 (allocated; **requires a GC binding**, `language.md` §11.4). Dynamic files and the host API need the GC binding, selected with `--gc-binding` (`language.md` §0.3, §11.4, Q61, Q128, Q158).
- **Anchor:** `spec/dyn.md` (§2 the library type, §3 dynamic files, §4 host API, §5 interaction); `spec/language.md` §4.5, §6.1, §7.1, §8.5, §11.4, Annex A Q101, Q128; `spec/memory.md` §2b (`RefCell`); `spec/borrow-checker.md` §10.1; `spec/errors.md` §2.3 (`try_as_i64`).
- **Depends on:** `std/cell` (`RefCell`), `std/str` (none public; `String` appears in `std/json`), `std/hash` (for `DynMap` internals, L-dyn-3), `std/error` (`Error(DynErr)`, Q177). `std/json` and `std/derive` depend on this module.
- **Replaces:** nothing in C99; replaces ad-hoc tagged-union and `void *` value representations of scripting hosts.

## 1. Purpose and scope

`Dyn` is dynamic *data*: a `Copy` tagged value over null, bool, integer, float, string, list, map, function and host object, with explicit conversions in static SafeC and implicit ones in dynamic files (`pragma(dynamic);`, `spec/dyn.md` §3). It is not a trait object (`generics.md` §5). This module specifies the library half (Layer 1, `dyn.md` §2); the dynamic-file desugaring (Layer 2) is the compiler's, and the helper functions it lowers to are listed in §6.8.

Not provided: a garbage-collector API (the GC binding, `language.md` §11.4), a script interpreter, a regular-expression or date type, and `Dyn` values that cross threads (`Dyn` is neither `Send` nor `Sync` without a thread-aware GC binding).

## 2. Import

```
use dyn = include(std/dyn.sc);     // dyn.Dyn, dyn.DynTag, ...
include(std/dyn.sc);               // Dyn, DynTag, IntoDyn, FromDyn, DynErr, DynErrKind, DynList, DynMap, DynFn, HostObj, DynIter, HostVtable
```

A dynamic file (`pragma(dynamic);`) imports it like any file; `list` and `map` are then reserved words, but no name of this module is.

## 3. Types

```
pub struct Dyn { /* opaque: 16-byte tagged union or 8-byte NaN-boxed word, dyn.md §2.1 */ }
pub enum DynTag { Null, Bool, Int, Float, Str, List, Map, Fn, Host }          // (new) Null is variant 0
pub struct DynList { /* private: elements in a RefCell */ }
pub struct DynMap  { /* private: entries in a RefCell */ }
pub struct DynFn   { /* private */ }
pub struct HostObj { /* private: opaque host pointer + HostVtable */ }
pub struct DynStr  { /* private: GC-owned bytes of a Str variant */ }
pub struct DynIter { /* private: iteration state, §6.6 */ }
pub struct HostVtable { /* extern "C" layout, §6.7 */ }

pragma(non_exhaustive)
pub enum DynErrKind { WrongTag, MissingField, OutOfRange, UnknownVariant }   // (new, Q177) append-only (Q173)
pub struct DynErr { pub kind: DynErrKind, pub field: str(static) }          // (new, Q177)
```

Variants are inspected with `tag()`, not matched: the representation is the implementation's choice (`dyn.md` §2.1).

`DynErr` and `DynErrKind` (Q177, moved here from `std/derive`): plain value types, `Copy`, `Send`, `Sync`, not `Zeroable` (`field` is a `str(static)`), no `Drop`, not owners, not GC-carrying. `field` is the field or type name that failed; for `UnknownVariant` it is the enum name. `DynErrKind` is declared `pragma(non_exhaustive)` (Q173): outside this unit a `match` on it needs a `default` arm (E322), and kinds are only appended (`lib/README.md` Conventions). Meaning of the kinds: `WrongTag` the `Dyn` has the wrong tag; `MissingField` a map has no entry for the field; `OutOfRange` an `Int` does not fit the target integer type (a negative value read as `u64`, an `Int` outside `i32`, ...); `UnknownVariant` a `Str` or `"tag"` entry names no variant.

| Property | `Dyn` | `DynList`, `DynMap`, `DynFn`, `HostObj`, `DynStr` | `DynIter` |
|---|---|---|---|
| `Copy` | yes: it contains no `own(T)` (`dyn.md` §2.2); copying copies inline payload or the `gc` handle | not applicable: reached only as `gc(DynList)` etc. | yes (it holds a `Dyn` and indices) |
| `Zeroable` | yes: the all-zero value is `Null` in either layout (`dyn.md` §2.1) | no | yes |
| `Drop` | no | no: they contain no owners (`language.md` §11.4) | no |
| GC-carrying | yes (E013 in untraced storage, such as an arena) | yes | yes |
| `Send` / `Sync` | neither, unless a thread-aware GC binding states otherwise (`concurrency.md` §3) | same | same |
| Variance | not generic | not generic | not generic |
| C layout | `ScDyn`, `typedef struct { uint8_t tag; union { ... } as; } ScDyn;` or a NaN-boxed `uint64_t` | opaque | opaque |

`DynList` and `DynMap` keep their contents in a `RefCell` and hold its guard only for one operation (`dyn.md` §2.2): no operation returns a borrow into a container.

## 4. Requirements and satisfactions

```
pub requirement IntoDyn(T: type) { fn into_dyn(x: T) -> Dyn; }        // dyn.md §2.3
pub requirement FromDyn(T: type) { fn from_dyn(d: Dyn) -> Result(T, DynErr); }   // (new, Q177) inverse of IntoDyn

satisfy IntoDyn(bool)           { const into_dyn = ...; }              // all in this unit, orphan rule place 1 (rules.md H.3)
satisfy IntoDyn(i64)            { const into_dyn = ...; }
satisfy IntoDyn(f64)            { const into_dyn = ...; }
satisfy IntoDyn(str(static))    { const into_dyn = ...; }
satisfy IntoDyn(gc(DynList))    { const into_dyn = ...; }
satisfy IntoDyn(gc(DynMap))     { const into_dyn = ...; }
satisfy IntoDyn(gc(DynFn))      { const into_dyn = ...; }
satisfy IntoDyn(gc(HostObj))    { const into_dyn = ...; }

satisfy FromDyn(bool)           { const from_dyn = ...; }              // (new, Q177) WrongTag unless Bool
satisfy FromDyn(i64)            { const from_dyn = ...; }              // WrongTag unless Int
satisfy FromDyn(u64)            { const from_dyn = ...; }              // Int; OutOfRange on a negative value
satisfy FromDyn(f64)            { const from_dyn = ...; }              // Float or Int (as `to_f64`)
satisfy Error(DynErr)           { const message = DynErr.message; }    // (new, Q177) a fixed str(static) per kind

satisfy Index(Dyn, Dyn, Dyn)     { const has = Dyn.has;    const get = Dyn.get; }
satisfy IndexSet(Dyn, Dyn, Dyn)  { const set = Dyn.set; }
satisfy IntoIter(Dyn, DynIter)   { const into_iter = Dyn.iter; }
satisfy Iterator(DynIter, Dyn)   { const next = DynIter.next; }
satisfy PartialEq(Dyn)           { const equals = Dyn.deep_eq; }                // (new), see §6.8 and L-dyn-6
```

- `Dyn` satisfies neither `IndexRef` nor `IndexMut` (`dyn.md` §2.3, Q128): no `mut` borrow into a container cell can be formed. A shared-place read `&d[k]` therefore falls back to the `Index` copy (`language.md` §7.1, `Dyn` is `Copy`); a write through a nested index in a static file is E505 and is written through a copy of the inner handle (§6.4).
- **Who satisfies what (Q177).** `IntoDyn` and `FromDyn` are both declared here, not in the prelude. This unit satisfies them for the builtin and std types listed above; a user type satisfies them in its own unit (place 2 of the orphan rule, `rules.md` H.3), usually through `derive_dyn` (`derive.md` §5.5). `IntoDyn(...)` for any other type is E505 at the `Dyn.from` call; converting a different integer or float type is written with `as` first (`Dyn.from(n as i64)`). `IntoDyn(str(static))` carries only literals; borrowed text uses `Dyn.str_copy`.
- **`FromDyn`** reads a `Dyn` into a `T`, never traps on a malformed `Dyn` (it returns `Err(DynErr { kind, field })`) and has no laws. For the std satisfactions `field` is the type name (`"bool"`, `"i64"`, ...). `FromDyn(u64)` returns `Err(DynErr { kind: OutOfRange, field: "u64" })` on a negative `Int`. `DynErr.message` returns `"wrong Dyn tag"`, `"missing field"`, `"integer out of range"` or `"unknown variant"`, accepted as `str(a)` (`spec/errors.md` §3).
- **No `try_into_dyn` (Q177).** `IntoDyn` has the single operation `into_dyn`. There is no `IntoDyn(u64)`: a `u64` that may exceed `i64` is converted by the caller (test the range first, or use `i64.checked_from(u64, n)`, Q179, before `Dyn.from`). `derive_dyn` handles `u64`, `usize` and wider fields itself with a checked conversion that traps on overflow (`derive.md` §5.5). Untrusted `u64` values should be converted explicitly.
- `Dyn` is not satisfied for `Eq`, `Ord` or `Hash` (floats and cyclic graphs make the laws unsound).

## 5. Semantics shared by all operations

- **Tag errors trap.** An accessor or operator applied to a `Dyn` of the wrong tag traps (`language.md` §14.4) with a message naming the expected and the found tag (and, in a dynamic file, the source span). Checked variants (`try_as_*`, `at`) return `Option`.
- **Aliasing.** `DynList`, `DynMap`, `DynFn` and `HostObj` values are shared by every copy of the handle: mutation through one handle is visible through all. There is no deep copy except `deep_copy` (§6.5).
- **Allocation.** Every operation that creates a list, map, string or function allocates in the GC heap and aborts on failure like `gc.new` (`language.md` §11.4). Complexity below is per operation on the container and expected, not amortised against GC cost.
- **Cycles.** A list or map may contain itself. Operations that traverse (`deep_eq`, `deep_copy`, `std/json`) either bound their depth or detect cycles, as stated.

## 6. Functions and methods

All methods have receiver `self: Dyn` (by value; `Dyn` is `Copy`) unless a borrow is stated.

### 6.1 Construction

```
pub fn Dyn.nil() -> Dyn;   // named `nil` (not `null`, which is a reserved keyword per grammar.md)
pub fn Dyn.from(T: type, x: T) -> Dyn where IntoDyn(T);
pub fn Dyn.str_copy(s: str) -> Dyn;
pub fn Dyn.float_text(text: str) -> Dyn;              // a Float from JSON number text, as json.parse converts it; used by json.lit (Q196)
pub fn Dyn.list() -> Dyn;                                              // empty list
pub fn Dyn.map() -> Dyn;                                               // empty map
pub fn Dyn.from_fn(f: ([]Dyn) -> Dyn) -> Dyn;                          // (new) capture-free function pointer
pub fn Dyn.from_closure(f: gc(([]Dyn) -> Dyn)) -> Dyn;                 // (new) GC closure; may not capture an owner (E013)
pub unsafe fn Dyn.host(p: ptr(void), vt: ptr const HostVtable) -> Dyn; // (new) wraps a host object, §6.7
```

`Dyn.from` is one generic function (no overloading, Q84); it performs no allocation for `bool`, `i64`, `f64`, `str(static)`. `str_copy` copies the bytes into a `DynStr` (allocates O(len)), because `Dyn` has no lifetime (`dyn.md` §2.3, Q56). Zero value: `Dyn.nil()` equals the all-zero `Dyn`.

### 6.2 Inspection and extraction

```
pub fn Dyn.tag(self: Dyn) -> DynTag;
pub fn Dyn.is_null(self: Dyn) -> bool;
pub fn Dyn.as_bool(self: Dyn) -> bool;                                 // traps unless Bool
pub fn Dyn.as_i64(self: Dyn) -> i64;                                   // traps unless Int
pub fn Dyn.as_f64(self: Dyn) -> f64;                                   // traps unless Float
pub fn Dyn.as_str(a: lifetime, self: ref(a, Dyn)) -> str(a);           // traps unless Str
pub fn Dyn.try_as_bool(self: Dyn) -> Option(bool);                     // None on tag mismatch
pub fn Dyn.try_as_i64(self: Dyn) -> Option(i64);
pub fn Dyn.try_as_f64(self: Dyn) -> Option(f64);
pub fn Dyn.try_as_str(a: lifetime, self: ref(a, Dyn)) -> Option(str(a));
pub fn Dyn.to_f64(self: Dyn) -> f64;                                   // (new) Int or Float to f64; traps otherwise
pub fn Dyn.try_to_f64(self: Dyn) -> Option(f64);                       // (new)
```

`as_str` returns `str(a)` tied to the borrow of the `Dyn` (`dyn.md` §2.3): the text lives in the GC heap or is static, so it stays valid while the `Dyn` keeps it reachable. `as_*` do not convert between `Int` and `Float` (an `Int` read with `as_f64` traps); `to_f64` is the explicit numeric widening. `try_as_*` return the prelude `Option` (`dyn.md` §2.3 says "an `enum` option"; `errors.md` §2.3 uses `Option(i64)`).

### 6.3 Container operations (**new**, the names are the built-in methods of `dyn_invoke`)

```
pub fn Dyn.len(self: Dyn) -> usize;                    // List: elements; Map: entries; Str: bytes; other tags trap
pub fn Dyn.push(self: Dyn, v: Dyn);                    // List only: append, O(1) amortised
pub fn Dyn.pop(self: Dyn) -> Option(Dyn);              // List only
pub fn Dyn.insert_at(self: Dyn, i: usize, v: Dyn);     // List only: shift tail, O(len - i); traps when i > len (Q196)
pub fn Dyn.remove(self: Dyn, key: Dyn) -> Option(Dyn); // List: Int index, shifts; Map: Str key
pub fn Dyn.keys(self: Dyn) -> Dyn;                     // Map only: a new List of the Str keys, in map order
pub fn Dyn.at(self: Dyn, key: Dyn) -> Option(Dyn);     // checked read: None when absent or of the wrong key tag
pub fn Dyn.deep_copy(self: Dyn) -> Dyn;                // lists and maps copied recursively; traps on a cycle
```

A dynamic-file list literal `list[e1, e2]` lowers to `Dyn.list()` then `push` per element, and a map literal `map{k: v}` to `Dyn.map()` then `set` per entry, in source order (`dyn.md` §3 rule 2). In a dynamic file `d.len` lowers to `dyn_get_prop(d, "len")` and `d.push(x)` to `dyn_invoke(d, "push", ...)`.

### 6.4 Indexing (anchor, restated)

```
pub fn Dyn.has(self: ref(Dyn), key: Dyn) -> bool;
pub fn Dyn.get(self: ref(Dyn), key: Dyn) -> Dyn;       // traps when !self.has(key) (Q196)
pub fn Dyn.set(self: mut(Dyn), key: Dyn, value: Dyn);
```

- `List`: the key must be `Int`; `has` is `0 <= key < len`; `get` returns the element; `set` replaces element `key` and requires `0 <= key < len` (it does not extend; use `push`).
- `Map`: the key must be `Str` (keys are compared byte-wise); `has` tests presence; `get` returns the value; `set` inserts or replaces, a replaced key keeps its position. **Order (Q175):** a `Map` iterates (`keys`, the iterator of §6.6, `std/json`) in insertion order; `remove` keeps the order of the other entries.
- Any other receiver tag, or a key of the wrong tag, makes `has` false; `get` and `set` trap (a tag or range error checked by the runtime; there is no `requires`, so no static obligation is created, Q196). `d[k]` in value context is `get`; `d[k] = v` is `set` (the receiver of `set` is `mut(Dyn)`, so the base `d` of an assignment must be a `var` or a `mut` borrow even though the update goes through shared interior cells).
- **Nested writes.** `d[k][j] = v` is E505 in a static file (`Dyn` has no `IndexMut`); write `var inner = d[k]; inner[j] = v;`. The update is visible through `d` because both handles name one object (`dyn.md` §2.3, Q128). Dynamic files rewrite it automatically.
- Complexity: list O(1); map expected O(1).

### 6.5 Equality and copying

```
pub fn Dyn.deep_eq(self: Dyn, other: Dyn) -> bool;     // (new)
```

`deep_eq` is structural: same tag and equal payload; values of different tags are unequal, except `Int` and `Float`, which compare numerically by their exact mathematical values (`Int(2) == Float(2.0)`; never by converting the `Int` with `i as f64`, which would equate `Int(9007199254740993)` with `Float(9007199254740992.0)`; a `Float` that is NaN, infinite or not integral equals no `Int`); `Float` with `Float` uses IEEE `==` (`NaN != NaN`); lists compare element-wise, maps compare as sets of (key, value) pairs regardless of order; `Fn` and `Host` compare by identity. It traps with `cyclic structure` after a bounded depth (default 1024) rather than looping. O(size).

### 6.6 Iteration

`for x in d` uses `IntoIter(Dyn, DynIter)` (`language.md` §8.5, Q85, Q128):

```
pub fn Dyn.iter(self: Dyn) -> DynIter;
pub fn DynIter.next(self: mut(DynIter)) -> Option(Dyn);
```

A `List` yields its elements, a `Map` its keys as `Str`, a `Str` its bytes as `Int`; any other tag traps naming the tag (`dyn.md` §2.3). **(new)** semantics under mutation: a list iterator reads the element at its index each step and re-reads the length, so elements pushed during the loop are visited and removals may skip elements; a map iterator takes a snapshot of the key sequence when `iter` is called (O(n) allocation) and yields every snapshotted key, whether or not it has been removed since. No iterator invalidates or traps because of mutation.

### 6.7 Calls and host objects

```
pub fn Dyn.call(self: Dyn, args: []Dyn) -> Dyn;                    // Fn only; traps otherwise
pub fn Dyn.invoke(self: Dyn, name: str, args: []Dyn) -> Dyn;       // Host: forwards to the host vtable; others: the built-in methods of §6.3
```

`Dyn.call` runs the `DynFn`; the callee checks its own arity and argument tags and traps on mismatch. `invoke` on a `Host` calls `vtable.invoke(ptr, name, args, argc)`; on a built-in tag it resolves `name` among the §6.3 method names (an unknown name traps `no method`). The C host API of `dyn.md` §4 (`sc_vm_new`, `sc_vm_free`, `sc_dyn_int`, `sc_dyn_float`, `sc_dyn_str`, `sc_dyn_map`, `sc_dyn_list`, `sc_dyn_host`, `sc_vm_call`, header `<safec_dyn.h>`) is the C-side counterpart; `HostVtable` is the `extern "C"` struct `{ invoke: ..., finalize: ... }` of `ScHostVtable`. `Dyn.host` is `unsafe` because the caller asserts that `p` and the vtable outlive every `Dyn` that can reach them; a host finalizer is host code run at an unspecified time after collection and drops no SafeC value (`language.md` §11.4).

### 6.8 Dynamic-file helpers (**new**; names fixed by `dyn.md` §3 rule 3, signatures new)

```
pub fn dyn_add(a: Dyn, b: Dyn) -> Dyn;  pub fn dyn_sub(a: Dyn, b: Dyn) -> Dyn;  pub fn dyn_mul(a: Dyn, b: Dyn) -> Dyn;
pub fn dyn_div(a: Dyn, b: Dyn) -> Dyn;  pub fn dyn_rem(a: Dyn, b: Dyn) -> Dyn;  pub fn dyn_neg(a: Dyn) -> Dyn;
pub fn dyn_eq(a: Dyn, b: Dyn) -> bool;  pub fn dyn_lt(a: Dyn, b: Dyn) -> bool;  pub fn dyn_le(a: Dyn, b: Dyn) -> bool;
pub fn dyn_truthy(d: Dyn) -> bool;
pub fn dyn_invoke(d: Dyn, name: str, args: []Dyn) -> Dyn;   // = Dyn.invoke
pub fn dyn_get_prop(d: Dyn, name: str) -> Dyn;               // "len" and the other built-in properties
```

`!=`, `>` and `>=` lower to the negation and swaps of `dyn_eq`, `dyn_lt`, `dyn_le`. Semantics beyond the anchor: `Int op Int` wraps like `i64` (`language.md` §4.1), integer division and remainder by zero trap (§7.1); `Int op Float` and `Float op Float` compute in `f64` (the arithmetic promotes the `Int`; only comparison is exact); `Str + Str` concatenates into a new `DynStr`; `<` and `<=` order two numbers or two strings (byte-wise); any other operand tags trap with both tags named. `dyn_eq` is `deep_eq` on the two operands: it yields `false` for different tags except `Int`/`Float`, which compare numerically by exact value (L-dyn-5, L-dyn-7), so `x == null` is `false` for any non-`Null` `x`, never a trap. `dyn_lt` and `dyn_le` order an `Int` against a `Float` by exact value in the same way, never through `i as f64`. `dyn_truthy` is false exactly for `Null` and `Bool(false)`.

## 7. Errors

`std/dyn` declares one error type, `DynErr` (§3, Q177), returned by `FromDyn.from_dyn`; every other failure is a trap or an `Option`. Diagnostics raised by misuse:
- E505: `Dyn.from` of a type without `IntoDyn` (a user type needs a `satisfy IntoDyn` in its own unit, usually `derive_dyn`); `d[k][j] = v` (no `IndexMut`); `&d[k]`-style borrowed-place writes.
- E013: a `Dyn` (or any GC-carrying value) in an arena or other untraced storage; a closure given to `from_closure` that captures an owner.
- E001: `^d` on a `gc` object directly (safe code forms only shared borrows of GC objects, `language.md` §11.4).
- Traps: tag mismatch, absent key in `get`/`set`, list index out of range, `no method`, `cyclic structure`, arithmetic on mismatched tags, division by zero.

## 8. Safety

- `unsafe` surface: the module is written with `unsafe` (GC allocation, `RefCell` internals, tag decoding). Public `unsafe`: `Dyn.host` only.
- Invariants: a `Dyn` tag always matches its payload; a `gc(...)` handle in a `Dyn` always points at a live GC object of the tagged kind; no container returns a borrow into its cells (guards last one operation), so safe code cannot hold a reference across a mutation (`dyn.md` §2.2).
- `DynList` and `DynMap` contain no owners, so they may live in the GC heap (`language.md` §11.4): their storage is private collectable memory, not `Vec`/`Map` (L-dyn-3).
- `Dyn` is excluded from `by proof` defs because it contains `gc(...)` (`rules.md` C.5; `dyn.md` §2.2). No `unsafe satisfy`.

## 9. C lowering and platform

- `Dyn` lowers to `ScDyn` (16-byte tagged union, or NaN-boxed `uint64_t`; implementation choice); the C host API is `<safec_dyn.h>` (`dyn.md` §4). Helpers (`dyn_add`, ...) are C99 functions in libsafec.
- GC: collected allocation through the GC binding (first binding: Boehm-Demers-Weiser libgc). A program that uses `Dyn` links it. Threads: the GC binding registers task threads; `Dyn` stays confined to one thread (`language.md` §11.4).
- A static file's output carries no RTTI or name lookup (design rule 5); `Dyn` use links the GC binding (Q171: linked = selected ∩ used), and a dynamic unit emits the public-function name table for `sc_vm_call` (`dyn.md` §5, Q128).
- Freestanding: unavailable without a GC binding.

## 10. Examples

```
include(std/dyn.sc);                               // Dyn unqualified, as used below

fn demo() -> i64 {
    var cfg = Dyn.map();
    cfg["n"] = Dyn.from(41 as i64);                // IndexSet; other integer types need `as` first
    cfg["name"] = Dyn.str_copy("x");
    var inner = Dyn.map();
    cfg["limits"] = inner;
    inner["max"] = Dyn.from(10 as i64);                  // visible through cfg: one shared object
    const n: i64 = cfg["n"].as_i64() + 1;          // get, then a checked extraction
    for k in cfg { /* k: Dyn (Str keys) */ }
    return n + cfg["limits"]["max"].as_i64();
}
```

## 11. Open questions

1. **L-dyn-1: `DynMap` iteration and key order.** `dyn.md` is silent; `Map` is Q17. `std/json` output order is the `DynMap` order. Options: insertion order (recommended: round-trips configuration files in the order written, deterministic); unspecified. **Resolved (Q175):** insertion order, as for `Map` (`map.md` §7); equality (`deep_eq`) ignores it.
2. **L-dyn-2: key tags of `DynMap`.** **Resolved (group C):** `Str` keys only; `set` with another tag traps. `dyn.md` §2.3 says a map is read "by `Str` key" but §3 allows `map{ k: v }` with any key expression "usually a string literal". Recommended: `Str` keys only (`set` with another tag traps); allowing `Int` keys would break JSON and `keys()` typing.
3. **L-dyn-3: storage of `DynList`/`DynMap`.** **Resolved (Q137):** `Vec`/`Map` are always owners with `Drop`, so `DynList`/`DynMap` use private collectable storage built in `unsafe` on the binding's collected allocation of a byte count (`language.md` §11.4); safe user-built GC vectors are a non-goal.
4. **L-dyn-4: `Dyn.from(str)` for borrowed text and `IntoDyn(str(static))`.** **Resolved (group C):** unchanged; only literals box without a copy, use `str_copy` for the rest. Only literals box without a copy. Recommended unchanged; `str_copy` for the rest.
5. **L-dyn-5: `==` across tags.** **Resolved (group C):** values of different tags are unequal, except `Int`/`Float`, which compare numerically by exact mathematical value (`deep_eq`, `dyn_eq`; see L-dyn-7). `dyn.md` §3 says type mismatches of operators trap. For `==`/`!=` that makes `x == null` trap for an `Int`. Options: `false` across tags with `Null` comparable to anything (recommended); trap as for arithmetic.
6. **L-dyn-6: `PartialEq(Dyn)`.** **Resolved (group C):** satisfy `PartialEq` (structural, `deep_eq`), not `Eq`. A satisfaction would give generic code `==` on `Dyn` in static files; `Dyn` equality is partial (NaN, cycles). Recommended: satisfy `PartialEq` (structural, `deep_eq`) but not `Eq`.
7. **L-dyn-7: numeric tower.** **Resolved (group C):** `Int` and `Float` promote in arithmetic, and compare by exact mathematical value, never `i as f64` (`==`, `<`, `<=`). `Int` with `Float` arithmetic promotes (§6.8); the anchor names only "type mismatches trap". Options: promote (recommended); trap.
8. **L-dyn-8: `Dyn` and tasks.** **Resolved (group C):** `Dyn` is not `Send`; no change. `Dyn` is not `Send`; `scope` tasks cannot share a script value. A thread-aware GC binding (`language.md` §11.4) may state otherwise; no change proposed here.
