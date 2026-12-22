// source: refs/rust/src/llvm-project/clang/test/Sema/invalid-init-diag.c
// tags: sema
// review: fixed a -> const and the xx.x read moved into statement-form unsafe (ISS-181/173)
// c-note: upstream expects "with an expression of incompatible type 'int'"
// for `struct {int x;} x = a;` (a scalar int initialising a struct). An ok_
// file must be well formed, so the initializer keeps the shape but with the
// matching struct value; the global int `a` is kept and read in main. The
// anonymous struct is named X. main is added (the C test has none).
struct X { x: i32 }
const a: i32 = 3;
var xx: X = X { x: 3 };
fn main() -> i32 {
    var v: i32 = 0;
    unsafe { v = xx.x; }
    return v - a;
}
