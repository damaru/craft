// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-ops-fp-minmax.c
// tags: sema aarch64
// review: ok
// c-note: expected-warning upstream for passing null to __atomic_fetch_min/
// max (the two nullPointerWarning lines); dropped for ok_ as instructed.
// The C test targets aarch64 with _Float16/__bf16/float/double pointers and
// __atomic_fetch_min/max builtins. SafeC has no _Atomic, no __atomic_*
// builtins, no ptr parameters (they do not lower) and no f16 type (f16 is a
// reserved name, E114), so each pointer becomes an i32 slot holding the
// stored value, and fetch_min/fetch_max become plain helper functions over
// f32/f64 values. memory_checks has no main upstream; the helpers are called
// from an added main with non-trapping constant-safe arguments (the null
// arguments are replaced by a literal 0.0 stored in the slot variable, and
// the null warning is not reproduced). min16/maxbf16 keep the C values
// 1.0/2.0 as f32.
fn fetch_min_f32(slot: f32, v: f32) -> f32 {
    if (v < slot) {
        return v;
    }
    return slot;
}

fn fetch_max_f32(slot: f32, v: f32) -> f32 {
    if (v > slot) {
        return v;
    }
    return slot;
}

fn fetch_min_f64(slot: f64, v: f64) -> f64 {
    if (v < slot) {
        return v;
    }
    return slot;
}

fn fetch_max_f64(slot: f64, v: f64) -> f64 {
    if (v > slot) {
        return v;
    }
    return slot;
}

fn memory_checks(p16: f32, pbf: f32, pf: f32, pd: f64) -> i32 {
    var r1: f32 = fetch_min_f32(p16, 1.0);
    var r2: f32 = fetch_max_f32(pbf, 2.0);
    var r3: f32 = fetch_min_f32(pf, 3.0);
    var r4: f64 = fetch_max_f64(pd, 4.0);
    if (r1 > 1.0) { return 1; }
    if (r2 < 2.0) { return 2; }
    if (r3 > 3.0) { return 3; }
    if (r4 < 4.0) { return 4; }
    return 0;
}

fn nullPointerWarning() -> i32 {
    var slotf: f32 = 0.0;
    var r1: f32 = fetch_min_f32(slotf, 42.0);
    var r2: f32 = fetch_max_f32(slotf, 42.0);
    if (r1 > 42.0) { return 1; }
    if (r2 < 42.0) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = memory_checks(5.0, 1.0, 5.0, 1.0);
    bad += nullPointerWarning();
    return bad;
}
