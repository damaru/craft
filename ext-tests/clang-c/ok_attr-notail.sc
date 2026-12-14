// source: refs/rust/src/llvm-project/clang/test/Sema/attr-notail.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `g0` became const
// c-note: upstream expects two errors (not_tail_called is incompatible with
// always_inline, in both orders), a warning that not_tail_called on int
// variable g0 only applies to functions, and an error that it takes no
// arguments on foo2. SafeC has no such attributes, so all four diagnostics
// drop out: callee0/callee1 become plain functions (foo's ternary becomes an
// if/else expression, same shape), g0 keeps its int shape without the
// attribute, and foo2 drops the attribute with its argument. `main` added
// for run mode (the C file is syntax-only, no main).
const g0: i32 = 0;

fn callee0() -> i32 {
    return 0;
}

fn callee1() -> i32 {
    return 1;
}

fn foo(a: i32) -> i32 {
    return if (a != 0) { callee0() } else { callee1() };
}

fn foo2(a: i32) -> i32 {
    return a + 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo(1) != 0) { bad += 1; }
    if (foo(0) != 1) { bad += 1; }
    if (foo2(41) != 42) { bad += 1; }
    if (g0 != 0) { bad += 1; }
    return bad;
}
