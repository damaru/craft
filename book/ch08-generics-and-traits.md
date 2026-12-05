# Chapter 8. Generics, Requirements, and Trait Objects

SafeC uses one uniform compile-time parameter syntax — `T: type`, `a: lifetime`, `const n: T` inside parentheses — across structs, enums, functions, methods, and requirements (`spec/generics.md`). There are no `<T>` angle brackets and no unsized types.

## 8.1 Generic Structs, Functions, and Methods

Compile-time parameters precede value parameters (`book/examples/ch-08/generic_stack.sc`):

```
pub struct Stack(T: type) {
    buf: [16]T,
    len: usize,
}

pub fn Stack(T: type).new() -> Stack(T) where Zeroable(T) {
    return Stack(T) { buf: [16]T{}, len: 0 };
}

pub fn Stack(T: type).push(self: ^Stack(T), v: T) -> bool {
    if self.len >= 16 {
        return false;
    }
    self.buf[self.len] = v;
    self.len += 1;
    return true;
}

pub fn Stack(T: type).pop(self: ^Stack(T)) -> Option(T) where Copy(T) {
    if self.len == 0 {
        return None;
    }
    self.len -= 1;
    return Some(self.buf[self.len]);
}

fn main() -> i32 {
    var st = Stack(i32).new();
    st.push(10);
    st.push(32);
    const a = st.pop() or 0;
    const b = st.pop() or 0;
    return a + b;
}
```

Generic definitions are type-checked once against their `where` constraints and monomorphised per distinct concrete type argument tuple in C99 output. At function calls, `T: type` may be omitted when uniquely inferred from the value arguments.

## 8.2 Requirements, Satisfactions, and Operators

A `requirement` names operations and optional semantic laws (Chapter 10); a `satisfy` binds concrete functions to them:

- **Coherence (C1):** at most one satisfaction may exist for a given requirement and argument tuple across the whole program (duplicate or overlapping satisfactions are E506).
- **Orphan rule (H.3):** a satisfaction must live either in the requirement's unit or in the unit that declares its first type argument's head type.
- **Generic satisfactions:** `satisfy(T: type) Eq(Vec(T)) where Eq(T) { ... }` is supported with non-overlap checking (Q97).
- **Operators and indexing:** `+`/`-`/`*`/`/`/`%` resolve through `Add`/`Sub`/`Mul`/`Div`/`Rem`; `==`/`!=` through `PartialEq`/`Eq`; `<`/`<=`/`>`/`>=` through `PartialOrd`/`Ord`; and subscripting through `Index` (`x[k]`), `IndexRef` (`&x[k]`, `x[k].f`), `IndexMut` (`^x[k]`, `x[k].f = v`), and `IndexSet` (`x[k] = e`).

## 8.3 Custom Destructors (`Drop`)

Any type may register scope-end cleanup by satisfying `Drop` (`book/examples/ch-08/drop_guard.sc`):

```
use io = include("std/io.sc");

pub struct TraceGuard {
    tag: str(static),
}

fn trace_drop(self: ^TraceGuard) -> void {
    io.println(self.tag);
}

satisfy Drop(TraceGuard) {
    const drop = trace_drop;
}

fn main() -> i32 {
    const g = TraceGuard { tag: "leaving main" };
    return 0;
}
```

A `Drop` type is automatically an **owner** (non-`Copy`, non-`Zeroable`). Dropping a value runs its `Drop.drop` first, then drops its owned fields in reverse declaration order.

## 8.4 Fat-Pointer Trait Objects (`dyn_ref`, `dyn_mut`, `dyn_own`)

For runtime polymorphism without unsized types, SafeC provides three sized (two-pointer) constructors (`book/examples/ch-08/trait_objects.sc`):

```
pub requirement Shape(T: type) {
    fn area(self: ref(T)) -> f64;
}

pub struct Rect {
    pub w: f64,
    pub h: f64,
}

fn rect_area(self: ref(Rect)) -> f64 {
    return self.w * self.h;
}

satisfy Shape(Rect) {
    const area = rect_area;
}

fn total_area(a: lifetime, items: slice(a, dyn_ref(a, Shape))) -> f64 {
    var acc: f64 = 0.0;
    for s in items {
        acc += s.area();
    }
    return acc;
}

fn main() -> i32 {
    const r1 = Rect { w: 3.0, h: 4.0 };
    const r2 = Rect { w: 5.0, h: 2.0 };
    const arr: [2]dyn_ref(_, Shape) = [2]dyn_ref(_, Shape){
        &r1 as dyn_ref(_, Shape),
        &r2 as dyn_ref(_, Shape),
    };
    const tot = total_area(arr[..]);
    if tot > 20.0 { return 0; }
    return 1;
}
```

- `dyn_ref(a, R)` (`Copy`, shared, calls `self: ref(T)`), `dyn_mut(a, R)` (move-only, calls `ref`/`mut`), `dyn_own(R)` (owned, vtable carries `drop`, calls `ref`/`mut`/`own`).
- **Object safety:** `T` may appear only in the receiver position, with no extra compile-time parameters.
- **Lifetimes & threads:** `dyn_own(R)` requires `static` payloads; write `dyn_own(R + a)` for borrowing payloads and `dyn_own(R + Send + a)` for thread bounds.