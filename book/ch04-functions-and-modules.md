# Chapter 4. Functions, Methods, and Modules

Functions in SafeC follow C's call-by-value semantics, methods are syntactic sugar for qualified calls without `impl` blocks, private functions participate in Hindley-Milner type inference, closures make their captures and allocation explicit, and every file is a module.

## 4.1 Functions and `var` Parameters

Parameters are immutable by default. Prefixing a parameter with `var` makes the local binding mutable inside the callee without affecting the caller (`book/examples/ch-04/inference.sc`):

```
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

## 4.2 Type Inference

SafeC runs constraint-based Hindley-Milner (HM) inference in Step 4 of the pipeline (`spec/type-inference.md`):

- **Local bindings** (`var x = e;`, `const x = e;`) infer bidirectionally from `e` and subsequent uses in the body.
- **Private `fn` declarations** (such as `add` above) may omit parameter and return types. Each distinct call site (`add(10, 20)` for `i32`, `add(1.5, 2.5)` for `f64`) monomorphises the function to a concrete C99 implementation.
- **Boundaries require explicit types:** `pub fn`, `pub` methods, `extern "C"`, `theorem`/`law`, `comptime fn` proof defs, and struct/enum fields must always write explicit types.

## 4.3 Methods

A method is a function whose name is qualified by its type (`Type.name`) and whose first parameter is named `self` with an explicit receiver mode: `self: &T` (shared borrow), `self: ^T` (exclusive borrow), or `self: T` (by value) (`book/examples/ch-04/methods.sc`):

```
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

- `c.area()` is sugar for `Circle.area(&c)`, and `c.scale(3.0)` is sugar for `Circle.scale(^c, 3.0)`.
- Calling a `self: ^T` method on a `const` binding, a `const own(T)`, a `ref(T)`, or a `gc(T)` is a compile error.
- Methods must be declared in the unit that declares their type, and a method name may not clash with any field of its struct.
- In C99 output, a method lowers to `TypeName_method`.

## 4.4 Closures

SafeC has four closure forms; none allocates on the heap silently:

| Type | Sugar | Environment |
|---|---|---|
| `ref(a, (A) -> R)` | `&((A) -> R)` | Stack-allocated, non-escaping, shared captures |
| `mut(a, (A) -> R)` | `^((A) -> R)` | Stack-allocated, non-escaping, exclusive captures |
| `own((A) -> R)` | — | Heap-allocated via `box(...)`, moves captures |
| `gc((A) -> R)` | — | GC-allocated via `gc.new(...)`, moves captures |

Captures are listed explicitly with `use [&x, ^y]` (`book/examples/ch-04/closures.sc`):

```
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

Because `acc` holds a `Mut` loan on `sum`, `sum` cannot be read or mutated directly until `acc`'s last use (`apply_each`) finishes. Capture-free function literals have plain function-pointer type `(A) -> R`.

## 4.5 Modules and Visibility

Every `.sc` file is a separate unit. Top-level items and struct fields are **private by default**; `pub` exposes them to importers and gives `pub` functions and methods external C99 linkage (private items lower to `static`).

- `use io = include(std/io.sc);` imports the `pub` items of `std/io.sc` under the qualifier `io`. Standard-library modules are always named in this bare form, with the `.sc` extension and no quotes (the quoted form searches the including file's directory first and could pick up a local `std/io.sc`); `include(std/io.sc);` without `use` brings the names in unqualified.
- `include("file.sc");` brings the `pub` items of one of your own files directly into scope.
- Including the same canonical file multiple times loads it once; cyclic type/value imports are a compile error.