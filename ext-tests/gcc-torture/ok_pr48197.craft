// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr48197.c
// tags: portable c99 needs-libc
// c-note: sizeof(0LL)/sizeof(0U) become sizeof(c_longlong) /
// c-note: sizeof(c_uint); (short) conversions and the 0U xor are
// c-note: built through typed temporaries with explicit casts; the
// c-note: repeated comparisons use the staged values of each term.
const y: i32 = 0x8000;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var x: c_uint = (((y) as c_short) as c_uint);
    if (sizeof(c_longlong) == sizeof(c_uint)) {
        return 0;
    }
    var v1: c_uint = (((0 - 0x8000) as c_short) as c_uint);
    var t1: c_uint = (0 as c_uint) ^ v1;
    if ((0 as c_longlong) > (t1 as c_longlong)) {
        abort();
    }
    var t2: c_uint = (0 as c_uint) ^ x;
    if ((0 as c_longlong) > (t2 as c_longlong)) {
        abort();
    }
    var v3: c_uint = ((y as c_short) as c_uint);
    var t3: c_uint = (0 as c_uint) ^ v3;
    if ((0 as c_longlong) > (t3 as c_longlong)) {
        abort();
    }
    if ((t1 as c_longlong) < (0 as c_longlong)) {
        abort();
    }
    if ((t2 as c_longlong) < (0 as c_longlong)) {
        abort();
    }
    if ((t3 as c_longlong) < (0 as c_longlong)) {
        abort();
    }
    return 0;
}
