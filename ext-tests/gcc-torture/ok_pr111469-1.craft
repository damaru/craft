// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111469-1.c
// tags: portable c89 gcc-ext
// c-note: var globals f/g are read and dereferenced only inside unsafe;
// c-note: noinline dropped; the unused short result converts back to
// c-note: unsigned short on return; the global char *g is glog because
// c-note: the function gg already owns the name gg.
var gf: c_long = 0;
var glog: ptr c_char = null;
fn o() -> c_char {
    var l: c_char = 0;
    var fv: c_long = 0;
    unsafe {
        fv = gf;
    }
    while (fv != (0 as c_long)) {
    }
    unsafe {
        var gp: ptr c_char = glog;
        l = *gp;
    }
    return l;
}
fn gg(ua: c_ushort, ub: c_ushort) -> c_ushort {
    var d: c_short = 0;
    if (ua > ub) {
        d = ub as c_short;
    } else {
        var ov: c_char = o();
        d = ua as c_short;
    }
    return d as c_ushort;
}
fn main() -> i32 {
    var r: c_ushort = gg(3 as c_ushort, 2 as c_ushort);
    return 0;
}
