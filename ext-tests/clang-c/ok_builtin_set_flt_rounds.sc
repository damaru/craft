// source: refs/rust/src/llvm-project/clang/test/Sema/builtin_set_flt_rounds.c
// tags: sema
// review: fixed the upstream name test_builtin_set_flt_rounds restored
// c-note: upstream expects an error for passing a struct to
// __builtin_set_flt_rounds (and an unsupported-target error on mipsel).
// An ok_ test must check clean, so the struct argument is re-expressed
// as the integer 1, the only well-formed call in the file; SafeC has no
// __builtin_set_flt_rounds, so it is a plain helper that records the
// rounding mode in a local and returns it. main is added for run mode;
// the C test is -fsyntax-only and has none.
struct S { a: i32 }

fn set_flt_rounds(mode: i32) -> i32 {
    var r: i32 = mode;
    return r;
}

fn test_builtin_set_flt_rounds() -> i32 {
    var s: S = S { a: 0 };
    var v: i32 = set_flt_rounds(1);
    if (s.a != 0) { return 1; }
    return v;
}

fn main() -> i32 {
    if (test_builtin_set_flt_rounds() != 1) { return 1; }
    return 0;
}
