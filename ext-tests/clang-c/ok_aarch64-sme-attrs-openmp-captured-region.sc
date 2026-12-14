// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme-attrs-openmp-captured-region.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects errors for OpenMP captured regions inside streaming
// / ZA / ZT0 functions; the non-capturing `#pragma omp unroll` cases are fine.
// SafeC has no OpenMP, no streaming/ZA/ZT0 attributes and no pragmas, so all
// attributes and pragmas are dropped. The int* out parameter becomes a local
// [8]i32 because the emitter cannot lower ptr writes (E600-slice) and an array
// parameter is an immutable binding (E003). main is added.
fn compute(x: i32) -> i32 {
    return x;
}

fn streaming_openmp_captured_region() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn locally_streaming_openmp_captured_region() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn za_state_captured_region() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn new_za_state_captured_region() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn zt0_state_openmp_captured_region() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn new_zt0_state_openmp_captured_region() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn streaming_function_openmp() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn locally_streaming_openmp() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn arm_new_openmp() -> void {
    var out: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    for (var ci: i32 = 0; ci < 8; ci += 1) {
        out[ci] = compute(ci);
    }
}

fn main() -> i32 {
    return 0;
}
