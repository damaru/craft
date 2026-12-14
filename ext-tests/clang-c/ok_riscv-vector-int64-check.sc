// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-vector-int64-check.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 +f/+d/+zve32x/+zfh, -verify) expects
// 8 errors: vint64m1_t and vint64m1x2_t require the 'zve64x' extension
// (return type, local decl, (void) use, return stmt, per type). SafeC has
// no RVV types and no target-feature gating, so each sizeless type is an
// i32 alias and each function keeps its well-formed shape (make a local,
// use it, return it); the ok_ file is well formed as instructed, the
// expected errors are encoded only as data via req() returning the
// required extension class (1 for zve64x-gated i64 types) and checked in
// main. #include <riscv_vector.h> dropped. main added; C has none.
type vint64m1_t = i32;
type vint64m1x2_t = i32;

fn req(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 0;
}

fn foo() -> vint64m1_t {
    var i64m1: vint64m1_t = 0;
    var u: i32 = i64m1;
    return u + i64m1;
}

fn bar() -> vint64m1x2_t {
    var i64m1x2: vint64m1x2_t = 0;
    var u: i32 = i64m1x2;
    return u + i64m1x2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (req(1) != 1) { bad += 1; }
    if (req(2) != 1) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    if (bar() != 0) { bad += 1; }
    return bad;
}
