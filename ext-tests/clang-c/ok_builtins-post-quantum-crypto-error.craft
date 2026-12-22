// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-post-quantum-crypto-error.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify on pwr10 and on future with -future-vector: the
// __builtin_altivec_vmulhsh/vmulhuh calls are expected errors (need target
// feature future-vector) and the vec_mulh calls on short vectors are expected
// errors (call ambiguous, no short overload without __FUTURE_VECTOR__). An ok_
// test must check clean, so the vector signed/unsigned short operands flatten
// to i32 descriptors, __builtin_altivec_vmulhsh/vmulhuh become plain stub fns
// returning i32, and vec_mulh is resolved to a single stub fn (the flattened
// unambiguous overload); #include <altivec.h> and the expected-error/note
// annotations are dropped. The C test's assignments to the vector variables
// become local i32 results. main is added for run mode (the C test has none).
fn __builtin_altivec_vmulhsh(a: i32, b: i32) -> i32 { return a * b; }

fn __builtin_altivec_vmulhuh(a: i32, b: i32) -> i32 { return a * b; }

fn vec_mulh(a: i32, b: i32) -> i32 { return a * b; }

fn test_mulh_builtins() -> i32 {
    var vss_a: i32 = 0;
    var vss_b: i32 = 0;
    var vus_a: i32 = 0;
    var vus_b: i32 = 0;
    var r1: i32 = __builtin_altivec_vmulhsh(vss_a, vss_b);
    var r2: i32 = __builtin_altivec_vmulhuh(vus_a, vus_b);
    var r3: i32 = vec_mulh(vss_a, vss_b);
    var r4: i32 = vec_mulh(vus_a, vus_b);
    if (r1 == 9999) { return 1; }
    if (r2 == 9999) { return 1; }
    if (r3 == 9999) { return 1; }
    if (r4 == 9999) { return 1; }
    return 0;
}

fn main() -> i32 {
    return test_mulh_builtins();
}
