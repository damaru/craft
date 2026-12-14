// source: refs/rust/src/llvm-project/clang/test/Sema/attr-declspec-ignored.c
// tags: sema
// review: ok
// c-note: upstream expects warnings: __attribute__((visibility/aligned))
// placed before struct/union/enum is ignored ("place it after struct to
// apply to the type declaration"), at file scope, in a block, and on the
// definitions of D/E/F. An ok_ test must check clean: SafeC has no
// attributes and no ignored-attribute warnings, so the misplaced attributes
// are dropped and the type declarations are kept plain - A/B/C as structs
// (union/enum spelled as structs/i32 where the C kind has no SafeC use
// here, B gets a field since empty structs fail), and D/E/F type-plus-
// variable forms become a struct value plus scalar descriptors in a fn
// (block-scoped type items are E399, so the block declarations become
// plain locals). main is added for run mode; the C test has none.
struct A { x: i32 }
struct B { x: i32 }
struct D { x: i32 }
struct E { x: i32 }

enum C { C }
enum F { F }

fn func() -> i32 {
    var a_local: A = A { x: 1 };
    var b_local: B = B { x: 2 };
    var c_local: i32 = C.C as i32;
    return a_local.x + b_local.x + c_local;
}

fn main() -> i32 {
    var d: D = D { x: 4 };
    var e_val: E = E { x: 5 };
    var f_val: i32 = F.F as i32;
    var total: i32 = func() + d.x + e_val.x + f_val;
    if (total != 12) { return 1; }
    return 0;
}
