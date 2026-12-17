// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040709-3.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: this file only includes 20040709-2.c, inlined here. The T macro
// c-note: instantiations A-Z (packed bit-field structs with per-struct
// c-note: helper fns) collapse to one plain struct Bf and one parameterised
// c-note: test_one(mask, float_l) called 26 times; each k width becomes its
// c-note: mask and writes to k are truncated with & mask, as C bit-field
// c-note: assignment truncates. The byte-fill of packed storage becomes
// c-note: myrnd assignments to the plain fields; __builtin_classify_type
// c-note: selects the floating branch for W-Z, whose l becomes lf: f64 set
// c-note: to 5.25; long double maps to f64. test is a reserved name, hence
// c-note: test_one. rnd_state is u32 so its seed literal is in range.
struct Bf { i: c_ulonglong, j: c_ulonglong, k: c_ulonglong, l: c_ulonglong, lf: f64 }
var bf: Bf = Bf { i: 0, j: 0, k: 0, l: 0, lf: 0.0 };
var rnd_state: u32 = 1388815473;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn myrnd() -> c_uint {
    unsafe {
        rnd_state *= 1103515245 as u32;
        rnd_state += 12345 as u32;
        return ((rnd_state / (65536 as u32)) % (2048 as u32)) as c_uint;
    }
}
fn retme_bf(x: Bf) -> Bf {
    return x;
}
fn fn1_bf(x: c_uint, mask: c_ulonglong) -> c_ulonglong {
    var y: Bf = Bf { i: 0, j: 0, k: 0, l: 0, lf: 0.0 };
    unsafe {
        y = bf;
        y.k = (y.k + (x as c_ulonglong)) & mask;
        y = retme_bf(y);
        return y.k;
    }
}
fn fn2_bf(x: c_uint, mask: c_ulonglong) -> c_ulonglong {
    var y: Bf = Bf { i: 0, j: 0, k: 0, l: 0, lf: 0.0 };
    unsafe {
        y = bf;
        y.k = (y.k + (x as c_ulonglong)) & mask;
        y.k = (y.k % (15 as c_ulonglong)) & mask;
        return y.k;
    }
}
fn fn3_bf(x: c_uint, mask: c_ulonglong) -> c_ulonglong {
    unsafe {
        bf.k = (bf.k + (x as c_ulonglong)) & mask;
        return bf.k;
    }
}
fn test_one(mask: c_ulonglong, float_l: bool) -> void {
    var v: c_uint = 0;
    var av: c_uint = 0;
    var r: c_ulonglong = 0;
    var e2: c_ulonglong = 0;
    var x: Bf = Bf { i: 0, j: 0, k: 0, l: 0, lf: 0.0 };
    unsafe {
        bf.i = myrnd() as c_ulonglong;
        bf.j = myrnd() as c_ulonglong;
        bf.l = myrnd() as c_ulonglong;
        bf.lf = 0.0;
        if (float_l) {
            bf.lf = 5.25;
        }
        bf.k = mask;
        v = myrnd();
        av = myrnd();
        bf.k = (v as c_ulonglong) & mask;
        x = bf;
        r = fn1_bf(av, mask);
        if (x.i != bf.i || x.j != bf.j || x.k != bf.k || x.l != bf.l || x.lf != bf.lf || (((v as c_ulonglong) + (av as c_ulonglong)) & mask) != r) {
            abort();
        }
        v = myrnd();
        av = myrnd();
        bf.k = (v as c_ulonglong) & mask;
        x = bf;
        r = fn2_bf(av, mask);
        e2 = (v as c_ulonglong) + (av as c_ulonglong);
        e2 = e2 & mask;
        e2 = e2 % (15 as c_ulonglong);
        e2 = e2 & mask;
        if (x.i != bf.i || x.j != bf.j || x.k != bf.k || x.l != bf.l || x.lf != bf.lf || e2 != r) {
            abort();
        }
        v = myrnd();
        av = myrnd();
        bf.k = (v as c_ulonglong) & mask;
        x = bf;
        r = fn3_bf(av, mask);
        if (x.i != bf.i || x.j != bf.j || bf.k != r || x.l != bf.l || x.lf != bf.lf || (((v as c_ulonglong) + (av as c_ulonglong)) & mask) != r) {
            abort();
        }
    }
}
fn main() -> i32 {
    test_one(2047 as c_ulonglong, false);
    test_one(2047 as c_ulonglong, false);
    test_one(2047 as c_ulonglong, false);
    test_one(536870911 as c_ulonglong, false);
    test_one(536870911 as c_ulonglong, false);
    test_one(536870911 as c_ulonglong, false);
    test_one(63 as c_ulonglong, false);
    test_one(255 as c_ulonglong, false);
    test_one(1 as c_ulonglong, false);
    test_one(127 as c_ulonglong, false);
    test_one(63 as c_ulonglong, false);
    test_one(32767 as c_ulonglong, false);
    test_one(32767 as c_ulonglong, false);
    test_one(536870911 as c_ulonglong, false);
    test_one(536870911 as c_ulonglong, false);
    test_one(536870911 as c_ulonglong, false);
    test_one(4095 as c_ulonglong, false);
    test_one(3 as c_ulonglong, false);
    test_one(1 as c_ulonglong, false);
    test_one(127 as c_ulonglong, false);
    test_one(1 as c_ulonglong, false);
    test_one(1 as c_ulonglong, false);
    test_one(4095 as c_ulonglong, true);
    test_one(4095 as c_ulonglong, true);
    test_one(4095 as c_ulonglong, true);
    test_one(4095 as c_ulonglong, true);
    exit(0);
    return 0;
}
