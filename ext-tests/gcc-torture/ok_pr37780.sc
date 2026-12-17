// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr37780.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the noinline/noclone attributes are dropped. VAL is
// c-note: 8 * sizeof(int) = 32 on this target. __builtin_ctz and
// c-note: __builtin_clz become the plain helpers myctz/myclz,
// c-note: which loop over the c_uint bit pattern (logical shifts
// c-note: are divisions by 2); the guarded branches in the C code
// c-note: mean they are only called with nonzero arguments, and
// c-note: main only calls them with 0. __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
const VAL: i32 = 32;
fn myctz(v: i32) -> i32 {
    var u: c_uint = v as c_uint;
    var n: i32 = 0;
    while (true) {
        if (u == (0 as c_uint)) {
            break;
        }
        if ((u & (1 as c_uint)) != (0 as c_uint)) {
            break;
        }
        u = u / (2 as c_uint);
        n += 1;
    }
    return n;
}
fn myclz(v: i32) -> i32 {
    var u: c_uint = v as c_uint;
    var n: i32 = 0;
    var bit: c_uint = (32768 as c_uint) * (65536 as c_uint);
    while (true) {
        if (u == (0 as c_uint)) {
            break;
        }
        if ((u & bit) != (0 as c_uint)) {
            break;
        }
        bit = bit / (2 as c_uint);
        n += 1;
    }
    return n;
}
fn fooctz(i: i32) -> i32 {
    if (i == 0) {
        return VAL;
    }
    return myctz(i);
}
fn fooctz2(i: i32) -> i32 {
    if (i != 0) {
        return myctz(i);
    }
    return VAL;
}
fn fooctz3(i: c_uint) -> c_uint {
    if (i != (0 as c_uint)) {
        return myctz(i as i32) as c_uint;
    }
    return VAL as c_uint;
}
fn fooclz(i: i32) -> i32 {
    if (i == 0) {
        return VAL;
    }
    return myclz(i);
}
fn fooclz2(i: i32) -> i32 {
    if (i != 0) {
        return myclz(i);
    }
    return VAL;
}
fn fooclz3(i: c_uint) -> c_uint {
    if (i != (0 as c_uint)) {
        return myclz(i as i32) as c_uint;
    }
    return VAL as c_uint;
}
fn main() -> i32 {
    if (fooctz(0) != VAL || fooctz2(0) != VAL || fooctz3(0 as c_uint) != (VAL as c_uint) || fooclz(0) != VAL || fooclz2(0) != VAL || fooclz3(0 as c_uint) != (VAL as c_uint)) {
        abort();
    }
    return 0;
}
