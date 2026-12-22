// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/mzero2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the static globals become locals in main (item-level float
// c-note: constants are rejected); infinities/NaN are produced by the
// c-note: same runtime expressions. __builtin_memcmp becomes an extern
// c-note: memcmp declaration; sizeof(double) is the literal 8.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn expectv(value: f64, expected: f64) -> void {
    if (expected != expected) {
        if (value == value) {
            abort();
        }
    } else {
        if (value != value) {
            abort();
        } else {
            var r: c_int = 0 as c_int;
            unsafe {
                r = memcmp((&value) as ptr const void, (&expected) as ptr const void, 8 as usize);
            }
            if (r != (0 as c_int)) {
                abort();
            }
        }
    }
}
fn main() -> i32 {
    var pzero: f64 = 0.0;
    var nzero: f64 = -0.0;
    var pinf: f64 = 1.0 / pzero;
    var ninf: f64 = (0.0 - 1.0) / pzero;
    var nanv: f64 = pzero / pzero;
    expectv(pzero + pzero, pzero);
    expectv(pzero + nzero, pzero);
    expectv(nzero + pzero, pzero);
    expectv(nzero + nzero, nzero);
    expectv(pzero - pzero, pzero);
    expectv(pzero - nzero, pzero);
    expectv(nzero - pzero, nzero);
    expectv(nzero - nzero, pzero);
    expectv(pzero * pzero, pzero);
    expectv(pzero * nzero, nzero);
    expectv(nzero * pzero, nzero);
    expectv(nzero * nzero, pzero);
    expectv(1.0 * pzero, pzero);
    expectv((0.0 - 1.0) * pzero, nzero);
    expectv(1.0 * nzero, nzero);
    expectv((0.0 - 1.0) * nzero, pzero);
    expectv(pzero / pzero, nanv);
    expectv(pzero / nzero, nanv);
    expectv(nzero / pzero, nanv);
    expectv(nzero / nzero, nanv);
    expectv(1.0 / pzero, pinf);
    expectv((0.0 - 1.0) / pzero, ninf);
    expectv(1.0 / nzero, ninf);
    expectv((0.0 - 1.0) / nzero, pinf);
    exit(0);
    return 0;
}
