// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20140110-1.c
// tags: portable c89
// c-note: size_t is spelled c_ulong directly. reserve1 is an extern
// c-note: "C" declaration. q1 + t is formed inside unsafe, and the
// c-note: pointer difference q2 - q1 is computed through usize casts
// c-note: divided by the element size.
struct RangeMapRange {
    fromMin: c_uint,
    fromMax: c_uint,
    toMin: c_uint
}
extern "C" {
    fn reserve1() -> void;
}
fn f(q1: ptr RangeMapRange, t: c_ulong) -> void {
    var q2: ptr const RangeMapRange = null;
    unsafe {
        q2 = (q1 + (t as usize)) as ptr const RangeMapRange;
    }
    var n: c_ulong = 0;
    unsafe {
        n = (((q2 as usize) - (q1 as usize)) / sizeof(RangeMapRange)) as c_ulong;
    }
    if (n > (0 as c_ulong)) {
        reserve1();
    }
}
