// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991213-2.c
// tags: portable c89
// c-note: the funcp declarator is read as a pointer to a void
// c-note: function taking time_t (c_long); the address-of cast to
// c-note: time_t is sequenced through a temp inside unsafe. The
// c-note: comma loop is sequenced; the infinite loop has no return.
type time_t = c_long;
fn time2(funcp: (c_long) -> void, offset: c_long, okayp: ptr i32) -> i32 {
    var bits: i32 = 0;
    var t: c_long = 1 as c_long;
    while (t > (0 as c_long)) {
        bits += 1;
        t = t << bits;
    }
    if (t < (0 as c_long)) {
        t = 0 as c_long;
    } else {
        t = (1 as c_long) << bits;
    }
    while (true) {
        var tv: c_long = 0;
        unsafe {
            tv = ((&t) as ptr c_long) as c_long;
        }
        funcp(tv);
    }
}
