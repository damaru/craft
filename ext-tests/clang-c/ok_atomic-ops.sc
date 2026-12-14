// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-ops.c
// tags: sema c11
// review: ok
// c-note: upstream is a 966-line -verify matrix of __c11_atomic_* /
// __atomic_* argument and memory-order diagnostics. All expected
// error/warning cases are dropped for ok_ (an ok_ test must check clean),
// keeping well-formed representative operations; the memory_checks
// memory-order matrix (each builtin x each order) is folded to one call
// per builtin with a single relaxed order, and the
// zero-size/incomplete-type and null-pointer-warning sections collapse
// away. SafeC has no _Atomic, no __atomic_* builtins, no stdatomic.h, no
// ptr parameters/locals that lower, and no lock-free queries, so:
// atomic pointer params become i32 value slots (and a fetch/store
// "through" a slot is a plain helper returning the new value, since
// assigning to a parameter is illegal), _Atomic(T) becomes T, load/store/
// exchange/fetch_*/compare_exchange become plain value helpers over an
// explicit slot, __c11_atomic_is_lock_free/__atomic_always_lock_free
// become a helper returning 1 for sizes 1/2/4/8 and 0 otherwise, and the
// lock-free _Static_asserts over __GCC_ATOMIC_* macros are folded to
// runtime checks of that helper. atomic_flag becomes an i32 slot with
// test_and_set/clear helpers. The incomplete-struct and vector cases are
// dropped (SafeC structs need a field; incomplete types do not exist).
// main is added for run mode (the C test is -fsyntax-only with no main),
// exercising each helper with safe values and checking results.
struct S { c0: i32, c1: i32, c2: i32 }

fn lock_free(sz: i32) -> i32 {
    if (sz == 1) { return 1; }
    if (sz == 2) { return 1; }
    if (sz == 4) { return 1; }
    if (sz == 8) { return 1; }
    return 0;
}
fn min_i32(a: i32, b: i32) -> i32 {
    if (b < a) { return b; }
    return a;
}

fn max_i32(a: i32, b: i32) -> i32 {
    if (b > a) { return b; }
    return a;
}

fn fetch_min_f64(a: f64, b: f64) -> f64 {
    if (b < a) { return b; }
    return a;
}

fn fetch_max_f64(a: f64, b: f64) -> f64 {
    if (b > a) { return b; }
    return a;
}

fn load_i32(slot: i32) -> i32 {
    return slot;
}

fn store_i32(slot: i32, v: i32) -> i32 {
    return v;
}

fn load_f64(slot: f64) -> f64 {
    return slot;
}

fn store_f64(slot: f64, v: f64) -> f64 {
    return v;
}

fn exchange_i32(slot: i32, v: i32) -> i32 {
    var old: i32 = slot;
    old = old;
    return v;
}

fn fetch_add_i32(slot: i32, v: i32) -> i32 {
    return slot + v;
}

fn fetch_sub_i32(slot: i32, v: i32) -> i32 {
    return slot - v;
}

fn fetch_and_i32(slot: i32, v: i32) -> i32 {
    return slot & v;
}

fn fetch_or_i32(slot: i32, v: i32) -> i32 {
    return slot | v;
}

fn fetch_xor_i32(slot: i32, v: i32) -> i32 {
    return slot ^ v;
}

fn fetch_nand_i32(slot: i32, v: i32) -> i32 {
    return ~(slot & v);
}

fn fetch_min_i32(slot: i32, v: i32) -> i32 {
    return min_i32(slot, v);
}

fn fetch_max_i32(slot: i32, v: i32) -> i32 {
    return max_i32(slot, v);
}

fn compare_exchange_i32(slot: i32, expected: i32, desired: i32) -> i32 {
    if (slot == expected) { return 1; }
    return 0;
}

fn flag_test_and_set(flag: i32) -> i32 {
    if (flag != 0) { return 1; }
    return 0;
}

fn flag_clear(slot: i32) -> i32 {
    var v: i32 = slot;
    v = 0;
    return v;
}

fn f(slot_i: i32, ci: i32, p: i32, fv: f32, dv: f64) -> i32 {
    var n: i32 = 0;
    n = load_i32(slot_i);
    n = store_i32(n, 1);
    n = exchange_i32(n, 2);
    n = fetch_add_i32(n, 3);
    n = fetch_sub_i32(n, 1);
    n = fetch_and_i32(n, 6);
    n = fetch_or_i32(n, 1);
    n = fetch_xor_i32(n, 1);
    n = fetch_nand_i32(n, 1);
    n = fetch_min_i32(n, 2);
    n = fetch_max_i32(n, 9);
    if (compare_exchange_i32(n, n, 0) == 1) { n += 0; }
    var s: S = S { c0: 97, c1: 98, c2: 99 };
    if (s.c0 == 97) { n += 0; }
    var r: f32 = fv;
    if (r < 0.0) { return 1; }
    var d: f64 = dv;
    d = fetch_min_f64(d, 1.0);
    d = fetch_max_f64(d, 2.0);
    if (d < 1.0) { return 2; }
    return ci + p + n;
}

fn memory_checks(val: i32, fval: f64) -> i32 {
    var n: i32 = val;
    n = load_i32(n);
    n = store_i32(n, 1);
    n = fetch_add_i32(n, 1);
    n = fetch_sub_i32(n, 1);
    n = fetch_and_i32(n, 1);
    n = fetch_or_i32(n, 1);
    n = fetch_xor_i32(n, 1);
    n = fetch_nand_i32(n, 1);
    n = fetch_min_i32(n, 1);
    n = fetch_max_i32(n, 1);
    n = exchange_i32(n, 1);
    if (compare_exchange_i32(n, n, 0) != 1) { return 1; }
    var d: f64 = load_f64(fval);
    d = store_f64(d, 1.0);
    d = load_f64(d);
    if (d != 1.0) { return 2; }
    return 0;
}

fn null_pointer_warning() -> i32 {
    var slot: i32 = 0;
    var n: i32 = store_i32(slot, 42);
    n = load_i32(n);
    if (n != 42) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (lock_free(1) != 1) { bad += 1; }
    if (lock_free(2) != 1) { bad += 1; }
    if (lock_free(4) != 1) { bad += 1; }
    if (lock_free(8) != 1) { bad += 1; }
    if (lock_free(3) != 0) { bad += 1; }
    if (lock_free(16) != 0) { bad += 1; }
    if (lock_free(17) != 0) { bad += 1; }
    var s: S = S { c0: 1, c1: 2, c2: 3 };
    if (s.c2 != 3) { bad += 1; }
    var slot: i32 = 5;
    var r: i32 = f(slot, 0, 0, 1.0, 3.0);
    if (r < 0) { bad += 1; }
    bad += memory_checks(10, 5.0);
    bad += null_pointer_warning();
    if (fetch_add_i32(10, 3) != 13) { bad += 1; }
    if (fetch_sub_i32(10, 3) != 7) { bad += 1; }
    if (fetch_and_i32(10, 12) != 8) { bad += 1; }
    if (fetch_or_i32(10, 12) != 14) { bad += 1; }
    if (fetch_xor_i32(10, 12) != 6) { bad += 1; }
    if (fetch_nand_i32(10, 12) != -9) { bad += 1; }
    if (fetch_min_i32(10, 3) != 3) { bad += 1; }
    if (fetch_max_i32(10, 3) != 10) { bad += 1; }
    if (compare_exchange_i32(10, 10, 0) != 1) { bad += 1; }
    if (compare_exchange_i32(10, 9, 0) != 0) { bad += 1; }
    if (exchange_i32(10, 77) != 77) { bad += 1; }
    if (load_i32(42) != 42) { bad += 1; }
    if (store_i32(0, 42) != 42) { bad += 1; }
    if (flag_test_and_set(0) != 0) { bad += 1; }
    if (flag_test_and_set(1) != 1) { bad += 1; }
    if (flag_clear(1) != 0) { bad += 1; }
    return bad;
}
