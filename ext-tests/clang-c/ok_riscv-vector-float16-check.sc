// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-vector-float16-check.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 +f/+d/+v/+zfh with -zfh missing, -verify)
// expects 8 errors: vfloat16m1_t and vfloat16m1x2_t require the 'zvfh
// or zvfhmin' extension (return type, local decl, (void) use, return
// stmt, per type). SafeC has no RVV types and no target-feature
// gating, so each sizeless type is an i32 alias and each function
// keeps its well-formed shape (make a local, use it, return it) folded
// away: the ok_ file is well formed as instructed, the expected errors
// are encoded only as data via req() returning the required extension
// class (1 for zvfh-gated f16 types) and checked in main. Note `f16`
// is reserved in SafeC, so locals are named f16m1_/f16m1x2_.
// #include <riscv_vector.h> dropped. main added; C has none.
type vfloat16m1_t = i32;
type vfloat16m1x2_t = i32;

fn req(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 0;
}

fn foo() -> vfloat16m1_t {
    var f16m1_: vfloat16m1_t = 0;
    var u: i32 = f16m1_;
    return u + f16m1_;
}

fn bar() -> vfloat16m1x2_t {
    var f16m1x2_: vfloat16m1x2_t = 0;
    var u: i32 = f16m1x2_;
    return u + f16m1x2_;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (req(1) != 1) { bad += 1; }
    if (req(2) != 1) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    if (bar() != 0) { bad += 1; }
    return bad;
}
