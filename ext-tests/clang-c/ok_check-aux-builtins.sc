// source: refs/rust/src/llvm-project/clang/test/Sema/check-aux-builtins.c
// tags: sema openmp aarch64
// review: ok
// c-note: upstream expects one error (__builtin_cpu_is("INVALID")) under
// -fopenmp-is-target-device -aux-triple; the ok_ file keeps only the
// well-formed call func() -> main added (C has none; say so). SafeC has no
// __builtin_cpu_is, so it is a stub fn cpu_is(s: i32) -> i32 modelling the
// string arg as an i32 descriptor (1 = "atom", 0 = invalid), returning 1
// only for the valid name. `test`/`f16` n-a. str has no ==, hence descriptor.
// The invalid-name call is dropped so the file checks clean; keeping shape:
// func calls cpu_is(1) (valid) as upstream's first line.
fn cpu_is(s: i32) -> i32 {
    if (s == 1) { return 1; }
    return 0;
}

fn func() -> i32 {
    return cpu_is(1);
}

fn main() -> i32 {
    if (func() != 1) { return 1; }
    return 0;
}
