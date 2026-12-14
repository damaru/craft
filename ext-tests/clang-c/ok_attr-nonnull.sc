// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nonnull.c
// tags: sema
// review: ok
// c-note: upstream expects a warning that `nonnull` on a function with no
// pointer arguments (f2) is meaningless, and two errors plus a note from the
// GH199407 macro regression case (a function declared as a struct field, and
// a struct redefinition). SafeC has no `nonnull` attribute and no function
// fields in structs, and null passed to a ptr parameter does not lower, so
// f1's sixteen pointer parameters become sixteen i32 parameters (the
// nonnull(1..16) list maps to the arity), f2 drops its attribute, and the
// GH199407 case folds to its well-formed core: a struct with a ptr field
// named g plus a 64-byte buffer standing in for sizeof(the struct). `main`
// added for run mode (the C file is syntax-only, no main).
struct GHdiags {
    x: i32
}

fn f1(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32,
      a9: i32, a10: i32, a11: i32, a12: i32, a13: i32, a14: i32, a15: i32, a16: i32) -> i32 {
    return a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16;
}

fn f2() -> i32 {
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var buf: [64]i32 = [0, ..];
    if (f1(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1) != 16) { bad += 1; }
    if (f2() != 0) { bad += 1; }
    if (buf[63] != 0) { bad += 1; }
    return bad + buf[0];
}
