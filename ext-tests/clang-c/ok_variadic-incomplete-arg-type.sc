// source: refs/rust/src/llvm-project/clang/test/Sema/variadic-incomplete-arg-type.c
// tags: sema
// review: fixed E401: read-only global `errv` migrated to item-level `const`
// c-note: upstream is -verify: `typedef struct __CFError * CFErrorRef;`
//   (forward declaration, expected-note) and `junk(1, *error, (void)0)`
//   are expected-errors because the variadic argument types are incomplete
//   (struct __CFError by value, and void).
//   SafeC has no incomplete struct types, no pointer dereference lowering
//   and no void value, and local/global ptr does not lower (use
//   integers), so the ok_ file is made well formed keeping the shape:
//   __CFError becomes a plain struct with one i32 field, CFErrorRef
//   becomes a plain i32 handle global `errv` (0; `error` is a prelude
//   name, E209), junk keeps its (i32, ...) shape as three fixed i32
//   parameters whose sum it returns (ri0 = *error deref, ri1 = (void)0),
//   and main keeps the exact call junk(1, errv, 0); dispatching junk
//   only for the two shapes matches
//   the upstream expectation that junk is reached but the arguments are
//   rejected, here asserted as the well-formed sum instead. C main had
//   no return statement; the SafeC main returns junk's value (1) minus 1
//   so the program exits 0, and the shape is otherwise unchanged.
struct __CFError { f: i32 }
const errv: i32 = 0;

fn junk(a: i32, b: i32, c: i32) -> i32 {
    return a + b + c;
}

fn main() -> i32 {
    var cf: __CFError = __CFError { f: 0 };
    var sink: i32 = junk(1, errv, cf.f);
    return sink - 1;
}
