// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr120630.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the variadic foo is concretized to its single named parameter
// c-note: (the trailing arguments are unused); the comma-free path reads the
// c-note: var globals in unsafe and writes b back in unsafe; the ulong
// c-note: division by (ulong)-1 is sequenced explicitly; noipa dropped.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
var gc: i32 = 0;
var gd: c_uint = 1;
fn foo(x: ptr const c_char) -> i32 {
    var xp: ptr const c_char = x;
    var r: i32 = 0;
    unsafe {
        r = (*xp) as i32;
    }
    return r;
}
fn main() -> i32 {
    var av: i32 = 0;
    var cv: i32 = 0;
    unsafe {
        av = ga;
        cv = gc;
    }
    if (av != 0) {
        var sarr: [2]c_char = ['0' as c_char, 0];
        var rv: i32 = foo((&sarr[0]) as ptr const c_char);
    }
    var e: i32 = 0 - 1;
    if (av < 1) {
        e = cv;
        if (cv != 0) {
            while (true) {
            }
        }
    }
    var bv: i32 = ((((~e) as c_ulong) / ((0 as c_ulong) - (1 as c_ulong))) as i32);
    unsafe {
        gb = bv;
    }
    var dv: c_uint = 0;
    unsafe {
        dv = gd;
    }
    if (dv > (bv as c_uint)) {
        abort();
    }
    return 0;
}
