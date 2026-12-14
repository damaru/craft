// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-attribute-namespace.c
// tags: sema
// review: ok
// c-note: upstream exercises `#pragma clang attribute <ns>.push/pop` stacks
// (unmatched pops, out-of-order namespace pops, malformed `Misc. ()` /
// `Misc push` forms, and namespaced vs anonymous pushes), expecting errors
// and warnings throughout. SafeC has no attribute pragmas, so all pragmas
// are dropped and only the five function declarations they annotated are
// kept, in order, as definitions; an ok_ test cannot keep the expected
// errors. The C `test` is renamed test_fn because `test` is reserved. main
// is added for the run-mode area.
fn some_func() -> i32 { return 0; }

fn some_other_func() -> i32 { return 0; }

fn some_other_other_func() -> i32 { return 0; }

fn test_fn() -> i32 { return 0; }

fn test2() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    bad += some_func();
    bad += some_other_func();
    bad += some_other_other_func();
    bad += test_fn();
    bad += test2();
    return bad;
}
