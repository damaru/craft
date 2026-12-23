# Chapter 4. Functions, Methods, and Modules

Functions in Craft use C's call-by-value semantics, methods are qualified functions with explicit `self` receivers (no `impl` blocks), private functions participate in Hindley-Milner type inference, closures make every capture and heap allocation explicit, and every `.craft` file is a module.

## 4.1 Functions and `var` Parameters

Parameters are **immutable by default**. Prefixing a parameter with `var` makes the local parameter binding mutable inside the callee without mutating the caller's variable (`book/examples/ch-04/inference.craft`):

```craft
fn add(a, b) {
    return a + b;
}

fn clamp(var x: i32, lo: i32, hi: i32) -> i32 {
    if x < lo { x = lo; }
    if x > hi { x = hi; }
    return x;
}

fn main() -> i32 {
    const s1 = add(10, 20);
    const s2 = add(1.5, 2.5);
    if s2 > 3.0 {
        return clamp(s1, 0, 25);
    }
    return 0;
}
```

When a function actually needs to mutate the caller's value, it takes an exclusive borrow (`x: ^i32` / `x: mut(a, i32)`) instead of `var x: i32` (Chapter 5).

Functions that return no value write `-> void`. Unlike C, a non-`void` function must return a value along every reachable path; falling off the end of a non-`void` function is a compile error.

## 4.2 Hindley-Milner Type Inference

Craft runs constraint-based Hindley-Milner (HM) inference in Step 4 of the pipeline (`spec/type-inference.md`):

- **Local bindings** (`const x = e;`, `var x = e;`) infer bidirectionally from both the initializer and how `x` is used later in the block.
- **Private functions** (such as `add(a, b)` above) may omit parameter and return types. Craft generalizes the inferred scheme and monomorphises each distinct call site (`add(10, 20)` for `i32`, `add(1.5, 2.5)` for `f64`) into a concrete C99 function.
- **Explicit boundaries:** to keep interfaces readable, checkable in isolation, and fast to compile, **explicit types are required** on:
  - `pub fn` and `pub` methods;
  - `extern "C"` declarations;
  - `struct` and `enum` fields;
  - `theorem` and `comptime fn` proof definitions.
- **Inference limits:** inference never silently guesses an ownership or borrow mode (**E305**), never allows an infinite recursive type (**E312**), and asks for an annotation whenever a type remains unconstrained (**E311**).

## 4.3 Methods

A method is an ordinary function whose name is qualified by its receiver type (`Type.name`) and whose first parameter is named `self` with an explicit receiver mode (`book/examples/ch-04/methods.craft`):

```craft
pub struct Circle {
    pub r: f64,
}

pub fn Circle.area(self: &Circle) -> f64 {
    return 3.141592653589793 * self.r * self.r;
}

pub fn Circle.scale(self: ^Circle, k: f64) -> void {
    self.r *= k;
}

fn main() -> i32 {
    var c = Circle { r: 2.0 };
    c.scale(3.0);
    const a = c.area();
    if a > 100.0 { return 0; }
    return 1;
}
```

| Receiver | Meaning | Valid on |
|---|---|---|
| `self: &T` (`ref(a, T)`) | Shared read-only borrow | `const`, `var`, `&T`, `^T`, `own(T)`, `gc(T)` |
| `self: ^T` (`mut(a, T)`) | Exclusive mutable borrow | `var`, `var own(T)`, `^T` only |
| `self: T` | By-value (copies if `Copy`, moves if owner) | Any owned value |

Method rules to remember:

- **Method sugar:** `c.area()` desugars to `Circle.area(&c)`, and `c.scale(3.0)` desugars to `Circle.scale(^c, 3.0)`. Both forms are interchangeable; the qualified form is especially clear when passing a method as a function value.
- **Associated functions:** a function named `Type.new(...)` without a `self` parameter is an associated function, called as `Type.new(...)`.
- **Deep `const`:** calling a `self: ^T` method on a `const` binding, a `const own(T)`, a `ref(T)`, or a `gc(T)` is rejected (**E003**).
- **Coherence & layout:** methods must be declared in the same unit as their type (**E507**), and a method name may not collide with any field of its struct. A type that implements `Deref` (such as a lock guard) may not declare `self` methods (**E321**), preventing method-resolution ambiguity with the inner type.
- **C99 lowering:** `Circle.area` lowers to a mangled C function name (unmangled via `craft --demangle`).

## 4.4 Closures and Function Values

Craft distinguishes plain function pointers from closures that capture outer bindings. There are **no hidden heap allocations** — every closure's storage and capture mode is visible in its type:

| Type | Sugar | Environment storage | Captures allowed |
|---|---|---|---|
| `(A) -> R` | — | None (plain C function pointer) | None (capture-free only) |
| `ref(a, (A) -> R)` | `&((A) -> R)` | Stack, non-escaping | Shared borrows (`&x`) |
| `mut(a, (A) -> R)` | `^((A) -> R)` | Stack, non-escaping | Shared or exclusive borrows (`&x`, `^y`) |
| `own((A) -> R)` | — | Heap via `box(...)` | Moves owned values (no borrows; **E014**) |
| `gc((A) -> R)` | — | GC heap via `gc.new(...)` | Moves values (no borrows; **E014**) |

Captures are always listed explicitly in `use [...]` (`book/examples/ch-04/closures.craft`):

```craft
fn apply_each(xs: []i32, f: ^((i32) -> void)) -> void {
    for x in xs {
        f(x);
    }
}

fn main() -> i32 {
    const nums: [4]i32 = [1, 2, 3, 4];
    var sum: i32 = 0;
    const acc = (x: i32) use [^sum] -> void => {
        sum += x;
    };
    apply_each(nums[..], acc);
    return sum;
}
```

Key closure rules:

- **Explicit capture list:** referencing an outer variable not named in `use [...]`, or writing `^x` inside a shared stack closure, is error **E018**.
- **Borrow-checked captures:** `acc` holds a `Mut` loan on `sum` until `acc`'s last use (`apply_each`). Reading or modifying `sum` while `acc` is still live is **E001**, and letting a stack closure outlive a captured variable is **E014**.
- **Function pointers stay thin:** passing a capturing closure where a plain C-compatible function pointer `(A) -> R` is expected is error **E016**. Capture-free literals `(x: i32) -> i32 => x + 1` have type `(i32) -> i32` and pass directly to C callbacks.

## 4.5 Modules, Imports, and Visibility

Every `.craft` file is both a module and a compilation unit with its own compiled interface (`.crafti`).

- **Private by default:** top-level functions, types, constants, and struct fields are private to their file. Accessing a private item or field from another file is error **E204**. Marking an item `pub` exports it in the unit's interface and gives `pub` functions external C99 linkage (private functions lower to C `static`).
- **Standard-library imports (bare form):**
  - `use io = include(std/io.craft);` imports `std/io.craft`'s `pub` items under the qualifier `io`.
  - `include(std/io.craft);` brings `pub` items directly into scope unqualified (a collision between two unqualified imports is **E203**).
  - Always use the bare form (no quotes, with `.craft`) for standard library and `-I` wrapper modules.
- **Project-file imports (quoteless relative form):**
  - `use math = include(./math.craft);` or `include(./math.craft);` searches the current file's directory first; `../` reaches a parent directory.
  - Quoting the same path as a string remains equivalent, but the project convention is the quoteless `./` form.
- **Qualified C headers:** `use c = cinclude(stdlib.h);` namespaces C declarations so C names that collide with Craft prelude names (such as `c.free`) stay reachable without ambiguity.
- **Deduplication and cycles:** including the same canonical file multiple times loads and compiles it once. Import cycles are rejected with **E202**, naming the cycle.
- **Qualifiers cannot be shadowed:** a `use` qualifier shares the unit's namespace with locals and items (**E201**), and user items may not reuse prelude names (**E209**).

## 4.6 Exercises

1. Add a `Circle.circumference(self: &Circle) -> f64` method and a `Circle.unit() -> Circle` associated function to `methods.craft`.
2. Try passing `acc` from `closures.craft` to a helper `fn run_ptr(f: (i32) -> void) -> void`. Which error code is reported and why?
3. Write a private generic-by-inference helper `fn min_val(a, b)` and call it with both `i32` and `f64`. Then add `pub` to `min_val` and observe why explicit types are required at module boundaries.
4. Split `methods.craft` into two files: `geom.craft` (declaring `pub struct Circle` and its methods) and `main.craft` (importing it via `use geom = include(./geom.craft);`).

---
[← Chapter 3. Control Flow and Pattern Matching](ch03-control-flow.md) | [Index](index.md) | [Next: Chapter 5. Ownership, Borrowing, and Lifetimes →](ch05-ownership-and-borrowing.md)
