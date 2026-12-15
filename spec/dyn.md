# SafeC `Dyn` Type and Dynamic Files

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, and `spec/type-inference.md`.

Related: `spec/language.md` (§4.5, §4.8, §6.7, §7.1, §11.4, §15), `spec/rules.md` (§C.5, §H.6), `spec/borrow-checker.md` (§10.1), `spec/type-inference.md`.

---

## 1. Architecture: Two orthogonal layers

SafeC separates dynamic values from dynamic syntax into two layers:

1. **Layer 1 — `Dyn` (`libsafec`):** a regular, `Copy` tagged-union value type usable in ordinary static SafeC with no implicit conversions and no core-language changes.
2. **Layer 2 — dynamic files:** an opt-in, per-file frontend desugaring pass (before Step 4 type checking) that defaults omitted types to `Dyn`, enables implicit boxing and dynamic operators/method dispatch on `Dyn`, and preserves gradual static typing. A file opts in by declaring `pragma(dynamic);` (§3); the source, not a compiler flag, says which rules apply (Q101).

Neither layer is a trait object. `Dyn` is dynamic *data* over a fixed set of variants; runtime polymorphism over a requirement in static code uses the trait objects `dyn_ref`, `dyn_mut` and `dyn_own` of `spec/generics.md` §5, whose operations are checked statically against the requirement. The two coexist: a `Host` value (§4) may wrap a `dyn_own(R)` payload by forwarding its vtable calls.

---

## 2. Layer 1: The `Dyn` library type

### 2.1 Representation and C99 layout
`Dyn` is a value type whose variants cover inline primitives and GC-managed heap objects:

| Variant | Payload | Storage |
|---|---|---|
| `Null` | none | inline |
| `Bool` | `bool` | inline |
| `Int` | `i64` | inline |
| `Float` | `f64` | inline |
| `Str` | `str(static)`, or GC-owned string bytes (`gc(DynStr)`) | inline slice header for `str(static)`; GC heap otherwise |
| `List` | `gc(DynList)` | GC heap |
| `Map` | `gc(DynMap)` | GC heap |
| `Fn` | `gc(DynFn)` | GC heap |
| `Host` | `gc(HostObj)` | GC heap (opaque host pointer + vtable) |

In C99 lowering, `Dyn` is a 16-byte tagged union (`typedef struct { uint8_t tag; union { ... } as; } ScDyn;`) or an 8-byte NaN-boxed `uint64_t` (implementation choice; C host API uses opaque `ScDyn` accessors). Primitives incur zero heap allocation. `Dyn` is `Zeroable` (`spec/language.md` §6.1): its zero value is `Null`, so an implementation must represent `Null` as all-zero bits in either layout. **Inline strings in the 16-byte layout (Q196):** a `str(static)` held inline stores its pointer and a 32-bit length beside the tag; constructing a `Dyn` from a `str(static)` longer than 2^32 - 1 bytes traps.

### 2.2 Copyability, borrows, and proofs
- `Dyn` contains no `own(T)` and is therefore `Copy` (`spec/borrow-checker.md` §10.1). Copying a `Dyn` copies inline primitives or copies the `gc(...)` handle.
- Safe code may not form `^d` to mutate a GC object's internals directly (`spec/language.md` §11.4); `DynList` and `DynMap` keep their contents in a `RefCell` (`spec/memory.md` §2b) and hold a guard only for the duration of one operation.
- **Order (Q175).** A `DynMap` keeps its entries in **insertion order**: `keys`, iteration and `std/json` output visit them in the order the keys were first set, and replacing the value of an existing key keeps its position. Map equality (`deep_eq`) ignores the order.
- **Storage (Q137).** `std/dyn` builds `DynList` and `DynMap` in `unsafe` on the binding's collected allocation of a byte count (`spec/language.md` §11.4), not on `Vec`/`Map`: those are always owners with `Drop` (`spec/memory.md` §2a) and could not live inside `gc(DynList)` (E013). `Dyn` is on the interior-mutability list (`spec/language.md` §7.2, Q155).
- `Dyn` is GC-carrying (`spec/language.md` §11.4): an owner that holds a `Dyn` is allocated in traced storage, an untraced arena rejects it (E013), and in static SafeC `Dyn` is neither `Send` nor `Sync` unless a thread-aware GC binding is linked. `DynList`, `DynMap`, `DynFn` and `HostObj` contain no owners (§11.4); a host object's resources are released by the host, not by the collector.
- Because `Dyn` contains `gc(...)`, `spec/rules.md` §C.5 automatically excludes `Dyn` from `by proof` defs with no changes to the proof core.

### 2.3 Static SafeC API (explicit conversions only)
In normal static SafeC (`language.md` §4.8, no implicit conversions):
- **Construction:** `Dyn.null()`, `Dyn.from(x)`, `Dyn.str_copy(s)`, `Dyn.list()`, `Dyn.map()`. SafeC has no overloading (`spec/language.md` §6.3, Q84), so `Dyn.from` is one generic function, `fn Dyn.from(T: type, x: T) -> Dyn where IntoDyn(T)`, over the requirement `requirement IntoDyn(T: type) { fn into_dyn(x: T) -> Dyn; }`. `IntoDyn` is not a prelude requirement: it is declared in `std/dyn`, the unit that declares `Dyn`, together with its inverse `FromDyn(T: type) { fn from_dyn(d: Dyn) -> Result(T, DynErr); }` (Q177), and dynamic-file desugaring reaches it through that unit. `std/dyn` satisfies `IntoDyn` for the builtin and std types it lists: `bool`, `i64`, `f64` and `str(static)` under place 1 of the orphan rule (the requirement's unit, rules.md H.3, Q95), and `gc(DynList)`, `gc(DynMap)`, `gc(DynFn)` and `gc(HostObj)`, whose types the same unit declares. A user type satisfies it in its own unit (place 2 of the orphan rule), usually through `derive_dyn` (`spec/lib/derive.md`). Any other type is E505 at the call. Converting another integer or float type is written with `as` first (`Dyn.from(n as i64)`); `IntoDyn` has the single operation `into_dyn`, with no fallible twin, so a `u64` or `usize` that may exceed `i64` is converted explicitly by the caller (`derive_dyn` traps on overflow, Q177).
- **Borrowed text:** `Dyn.str_copy(s: str)` (copies the bytes of a borrowed `str(a)` into a GC-owned `DynStr`, because `Dyn` has no lifetime and cannot hold a borrow, `spec/language.md` §4.4, Q56).
- **Inspection and extraction:** `d.tag()`, `d.is_null()`, `d.as_i64()`, `d.as_f64()`, `d.as_bool()`, `d.as_str()` (trapping on tag mismatch; checked `try_as_*` variants return an `enum` option). `as_str` has the receiver `self: ref(a, Dyn)` and returns `str(a)`: the text stays valid while the borrowed `Dyn` keeps its GC object reachable.
- **Indexing:** `Dyn` satisfies `Index(Dyn, Dyn, Dyn)` and `IndexSet(Dyn, Dyn, Dyn)` (`d[k]` reads list by `Int` index or map by `Str` key; `d[k] = v` writes/inserts).
- **Nested writes (Q128).** `Dyn` does not satisfy `IndexMut`: an element lives in a `DynList`/`DynMap` cell and a `mut` borrow into it would alias other handles. A write through a nested index such as `d[k][j] = v` is therefore E505 in a static file (`spec/language.md` §7.1, Q80). Because `Dyn` is a `Copy` handle and the containers mutate through interior cells, the write is expressed through a copy of the inner handle, which aliases the same GC object: `var inner = d[k]; inner[j] = v;`. The update is visible through `d`. In a dynamic file the frontend performs this rewrite itself (§3, rule 3).
- **Iteration:** `Dyn` satisfies `IntoIter(Dyn, DynIter)`, and `DynIter` satisfies `Iterator(DynIter, Dyn)` (`spec/language.md` §8.5, Q85). Iterating a `List` yields its elements, a `Map` its keys, and a `Str` its bytes as `Int` values; iterating any other tag traps with a diagnostic naming the tag. `for x in d` therefore works in static files as well as dynamic ones.
- **Calls:** `d.call(args)` invokes `DynFn`; `d.invoke("method", args)` invokes a method on `HostObj` or a built-in `Dyn` method.

---

## 3. Layer 2: dynamic files

**Declaration (Q101).** A file is a *dynamic file* when its first item is `pragma(dynamic);`. Nothing else makes a file dynamic: there is no `--dynamic` compiler flag, and the same source text always has the same meaning whatever flags are given. `pragma(dynamic)` anywhere other than as the first item is an error. A file without it is a static file, and the rules of this section never apply to it. Because every file is its own unit (`spec/language.md` §2.1, Q98), a program may mix static and dynamic files freely (§5). The interpreter's interactive prompt (REPL) and a script given to `safec run` with no `pragma` line are treated as if they began with `pragma(dynamic);`; this is a property of that entry point, not of compilation, and the compiler reports it on the first line of its output.

In a dynamic file the frontend applies four desugaring rules between Step 3 (parse/expand) and Step 4 (type checking/inference):

1. **Default type `Dyn`:** any parameter, return type, or `var`/`const` binding without an explicit type annotation defaults to `Dyn` (replacing Step-4 HM inference for those unannotated slots).
2. **Implicit boxing:**
   - Literals (`1`, `1.5`, `"hi"`, `true`, `null`) in `Dyn` positions lower to `Dyn.from(...)` (`Int` for integer literals, `Float` for float literals).
   - List literals `list[e1, e2, ...]` lower to `Dyn.list()` followed by one append per element, in order.
   - Map literals `map{ k1: v1, k2: v2, ... }` lower to `Dyn.map()` followed by one insertion per entry, in order; each key is an expression (usually a string literal) boxed to `Dyn`.
   - **Literal syntax (Q101).** A bare `[e1, e2]` is not a list literal and a bare `{ "k": v }` is not a map literal in any file: `[` at the start of an expression begins an array type or array literal (`spec/language.md` §4.3; capture lists follow the parameter list, §7.6, Q107), and `{` begins a block. The literal forms are introduced by the words `list` and `map` written immediately before `[` or `{`. In a dynamic file, `list` and `map` are reserved words: they cannot name a variable, function, type, or module, so `list[0]` is always the start of a literal and never indexing. In a static file they are ordinary identifiers and the literal forms do not exist. Trailing commas are allowed; `list[]` and `map{}` are the empty literals.
3. **Dynamic operators and method calls:**
   - Operators (`+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `!`) where either operand has type `Dyn` lower to runtime helpers (`dyn_add`, `dyn_eq`, `dyn_lt`, etc.). Type mismatches trap at run time with a diagnostic naming both tags and the source span.
   - `if cond` and `while cond` where `cond: Dyn` evaluate truthiness via `dyn_truthy(cond)` (`false` and `null` are falsy; all other values are truthy).
   - `d.m(args)` where `d: Dyn` lowers to `dyn_invoke(d, "m", args)` (built-in properties like `d.len` lower to `dyn_get_prop(d, "len")`).
   - `for x in d` where `d: Dyn` uses the `IntoIter(Dyn, DynIter)` satisfaction of §2.3 (`List` elements, `Map` keys, or `Str` bytes).
   - A write through a nested index whose base has type `Dyn`, such as `d[k][j] = v` or `d[k][j] += v`, is rewritten to bind each intermediate handle to a fresh `var` first (`var t = d[k]; t[j] = v;`), as §2.3 **Nested writes** describes; the write reaches the shared object.
4. **Gradual typing escape hatch:**
   - Any binding or parameter with an explicit static type (e.g. `var total: i64 = 0;`) remains unboxed native SafeC and participates in normal Step 4–5 type and borrow checking.
   - Crossing between a static type `T` and `Dyn` inserts an explicit `Dyn.from(x)` (boxing; for a non-literal `str(a)` the boxing is `Dyn.str_copy(x)`, §2.3) or `d.as_T()` (checked unboxing, trapping on tag mismatch).

---

## 4. Embedding C Host API

An embedding C host interacts with dynamic files (either compiled to C99 or run in SafeC's interpreter) through `<safec_dyn.h>`:

- `ScVm *sc_vm_new(void)` / `sc_vm_free(ScVm *)` — create/destroy a script runtime and GC heap.
- `ScDyn sc_dyn_int(int64_t)`, `sc_dyn_float(double)`, `sc_dyn_str(ScVm *, const char *, size_t)`, `sc_dyn_map(ScVm *)`, `sc_dyn_list(ScVm *)` — construct values.
- `ScDyn sc_dyn_host(ScVm *, void *ptr, const ScHostVtable *vt)` — wrap a host C object with a method-dispatch vtable (`invoke(void *ptr, const char *name, ScDyn *args, size_t argc) -> ScDyn`) and an optional host finalizer: a C callback the GC binding may run after the object is collected, at an unspecified time. It is host code; no SafeC value is dropped in it (`spec/language.md` §11.4).
- `ScDyn sc_vm_call(ScVm *, const char *fn_name, ScDyn *args, size_t argc)` — invoke a script function from C.

---

## 5. Interaction with static SafeC guarantees

- **Design rule 5 (Q128, Q154).** A static file's C output contains no runtime type information and no name lookup. Its only indirect calls go through function values, closures and trait-object vtables (`spec/generics.md` §5); each vtable is a constant table of function pointers built at compile time for one (requirement, type) pair and carries no type identity, so there is no downcast, no type test and no `any` type. A dynamic file, and every program that embeds the host API of §4, depends on libsafec runtime services instead: the collector, `Dyn` tags and dispatch helpers (`dyn_add`, `dyn_invoke`, ...), and, for `sc_vm_call`, a table of the names of the script's `pub` functions that the compiler emits for each dynamic unit. These are runtime type information and name lookup in the sense of design rule 5, so dynamic files are in the libsafec platform-binding tier of `spec/language.md` §0.3 (Q61) and are exempt from the rule's no-RTTI clause. The generated C is still conforming C99, and the build report lists every dynamic unit.

- Dynamic files do **not** weaken static files: a file without `pragma(dynamic);` is strictly typed with no implicit conversions (`language.md` §4.8) and no runtime dispatch (`rules.md` §H.6), whatever other files of the program are dynamic.
- Mixing static and dynamic files in one program is permitted through explicit `pub fn` signatures using `Dyn` or concrete C-ABI types. A `pub` function of a dynamic file must write every parameter and result type (`spec/type-inference.md` §2); the desugaring rules of §3 apply only inside the dynamic file's bodies.
- The compile-time function (SafeC macro) `json.lit(...)` (`std/json`, `spec/modules-and-tooling.md` §2, Q141) is a `comptime fn` that takes a compile-time constant string, usually a raw string (`json.lit(r#"{ "a": [1, 2] }"#)`, `spec/language.md` §5), and parses the JSON text itself, so it is usable in static files without the `list`/`map` literal forms; it expands to `Dyn.map()`/`Dyn.list()` construction calls. A JSON error is reported at the exact position inside the string; any other argument is an error at the call. A quote-argument form is deferred (`spec/language.md` Annex B).