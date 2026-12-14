// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-rvv-vector-log-ops.c
// tags: sema riscv
// review: ok
// c-note: upstream (-verify) expects one error per function:
// __builtin_elementwise_log/log10/log2 on a vfloat32mf2_t argument
// reports "1st argument must be a scalar or vector of floating-point
// types". SafeC has no RVV types or elementwise builtins, so
// vfloat32mf2_t is an i32 alias and each function keeps its
// well-formed shape returning its argument unchanged; the ok_ file is
// well formed as instructed. Header dropped; main added (C has none).
type vfloat32mf2_t = i32;

fn test_log_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_log10_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_log2_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_log_vv_i8mf8(3) != 3) { bad += 1; }
    if (test_log10_vv_i8mf8(4) != 4) { bad += 1; }
    if (test_log2_vv_i8mf8(5) != 5) { bad += 1; }
    return bad;
}
