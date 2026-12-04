# SafeC `Dyn` Type and `--dynamic` Mode

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, and `spec/type-inference.md`.

Related: `spec/language.md` (§4.5, §4.8, §6.7, §7.1, §11.4, §15), `spec/rules.md` (§C.5, §H.6), `spec/borrow-checker.md` (§10.1), `spec/type-inference.md`.

---

## 1. Architecture: Two orthogonal layers

SafeC separates dynamic values from dynamic syntax into two layers:

1. **Layer 1 — `Dyn` (`libsafec`):** a regular, `Copy` tagged-union value type usable in ordinary static SafeC with no implicit conversions and no core-language changes.
2. **Layer 2 — `--dynamic` mode:** an opt-in frontend desugaring pass (before Step 4 type checking) that defaults omitted types to `Dyn`, enables implicit boxing and dynamic operators/method dispatch on `Dyn`, and preserves gradual static typing.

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
| `Str` | `str` (or GC-backed string bytes) | inline slice header |
| `List` | `gc(DynList)` | GC heap |
| `Map` | `gc(DynMap)` | GC heap |
| `Fn` | `gc(DynFn)` | GC heap |
| `Host` | `gc(HostObj)` | GC heap (opaque host pointer + vtable) |

In C99 lowering, `Dyn` is a 16-byte tagged union (`typedef struct { uint8_t tag; union { ... } as; } ScDyn;`) or an 8-byte NaN-boxed `uint64_t` (implementation choice; C host API uses opaque `ScDyn` accessors). Primitives incur zero heap allocation.

### 2.2 Copyability, borrows, and proofs
- `Dyn` contains no `own(T)` and is therefore `Copy` (`spec/borrow-checker.md` §10.1). Copying a `Dyn` copies inline primitives or copies the `gc(...)` handle.
- Safe code may not form `^d` to mutate a GC object's internals directly (`spec/language.md` §11.4); `DynList` and `DynMap` mutate through `libsafec` interior-mutability cells.
- Because `Dyn` contains `gc(...)`, `spec/rules.md` §C.5 automatically excludes `Dyn` from `by proof` defs with no changes to the proof core.

### 2.3 Static SafeC API (explicit conversions only)
In normal static SafeC (`language.md` §4.8, no implicit conversions):
- **Construction:** `Dyn.null()`, `Dyn.from(x)` (for `bool`, `i64`, `f64`, `str`, `gc(DynList)`, `gc(DynMap)`, `gc(DynFn)`, `gc(HostObj)`), `Dyn.list()`, `Dyn.map()`.
- **Inspection and extraction:** `d.tag()`, `d.is_null()`, `d.as_i64()`, `d.as_f64()`, `d.as_bool()`, `d.as_str()` (trapping on tag mismatch; checked `try_as_*` variants return an `enum` option).
- **Indexing:** `Dyn` satisfies `Index(Dyn, Dyn, Dyn)` and `IndexSet(Dyn, Dyn, Dyn)` (`d[k]` reads list by `Int` index or map by `Str` key; `d[k] = v` writes/inserts).
- **Calls:** `d.call(args)` invokes `DynFn`; `d.invoke("method", args)` invokes a method on `HostObj` or a built-in `Dyn` method.

---

## 3. Layer 2: `--dynamic` scripting mode

When a translation unit is compiled or run in the interpreter with `--dynamic`, the frontend applies four desugaring rules between Step 3 (parse/expand) and Step 4 (type checking/inference):

1. **Default type `Dyn`:** any parameter, return type, or `var`/`const` binding without an explicit type annotation defaults to `Dyn` (replacing Step-4 HM inference for those unannotated slots).
2. **Implicit boxing:**
   - Literals (`1`, `1.5`, `"hi"`, `true`, `null`) in `Dyn` positions lower to `Dyn.from(...)` (`Int` for integer literals, `Float` for float literals).
   - List literals `[e1, e2, ...]` lower to `Dyn.list(...)`.
   - Map literals `{ "k": v, ... }` lower to `Dyn.map(...)`.
3. **Dynamic operators and method calls:**
   - Operators (`+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `!`) where either operand has type `Dyn` lower to runtime helpers (`dyn_add`, `dyn_eq`, `dyn_lt`, etc.). Type mismatches trap at run time with a diagnostic naming both tags and the source span.
   - `if cond` and `while cond` where `cond: Dyn` evaluate truthiness via `dyn_truthy(cond)` (`false` and `null` are falsy; all other values are truthy).
   - `d.m(args)` where `d: Dyn` lowers to `dyn_invoke(d, "m", args)` (built-in properties like `d.len` lower to `dyn_get_prop(d, "len")`).
   - `for x in d` where `d: Dyn` iterates over `List` elements, `Map` keys, or `Str` bytes.
4. **Gradual typing escape hatch:**
   - Any binding or parameter with an explicit static type (e.g. `var total: i64 = 0;`) remains unboxed native SafeC and participates in normal Step 4–5 type and borrow checking.
   - Crossing between a static type `T` and `Dyn` inserts an explicit `Dyn.from(x)` (boxing) or `d.as_T()` (checked unboxing, trapping on tag mismatch).

---

## 4. Embedding C Host API

An embedding C host interacts with `--dynamic` scripts (either compiled to C99 or run in SafeC's interpreter) through `<safec_dyn.h>`:

- `ScVm *sc_vm_new(void)` / `sc_vm_free(ScVm *)` — create/destroy a script runtime and GC heap.
- `ScDyn sc_dyn_int(int64_t)`, `sc_dyn_float(double)`, `sc_dyn_str(ScVm *, const char *, size_t)`, `sc_dyn_map(ScVm *)`, `sc_dyn_list(ScVm *)` — construct values.
- `ScDyn sc_dyn_host(ScVm *, void *ptr, const ScHostVtable *vt)` — wrap a host C object with a method-dispatch vtable (`invoke(void *ptr, const char *name, ScDyn *args, size_t argc) -> ScDyn`) and optional finalizer.
- `ScDyn sc_vm_call(ScVm *, const char *fn_name, ScDyn *args, size_t argc)` — invoke a script function from C.

---

## 5. Interaction with static SafeC guarantees

- `--dynamic` does **not** weaken static SafeC files compiled without the flag: static files remain strictly typed with no implicit conversions (`language.md` §4.8) and no runtime dispatch (`rules.md` §H.6).
- Mixing static and `--dynamic` units in one program is permitted through explicit `pub fn` signatures using `Dyn` or concrete C-ABI types.