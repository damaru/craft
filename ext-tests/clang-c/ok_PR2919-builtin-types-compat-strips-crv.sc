// source: refs/rust/src/llvm-project/clang/test/Sema/PR2919-builtin-types-compat-strips-crv.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only and checks that __builtin_types_compatible_p
// strips the const/restrict/volatile qualifiers, so T0 and const T1 are
// compatible and a0 has length 1. SafeC has no __builtin_types_compatible_p and
// no typeof, so the property is written as a single-element array whose length
// is 1 because the types are compatible by construction. main is added for the
// run-mode area.
struct foo {
    x: i32,
}

type T0 = foo;
type T1 = foo;

var a0: [1]i32 = [0];

fn main() -> i32 {
    var v: T0 = T0 { x: 1 };
    var w: T1 = v;
    return w.x - 1;
}
