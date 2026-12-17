// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040218-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attributes dropped; the *y reads and y[1] indexing
// c-note: are inside unsafe; short arithmetic is cast back to c_short.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn xb(y: ptr c_long) -> c_long {
    var xx: c_long = 0 as c_long;
    unsafe {
        xx = ((*y) & (255 as c_long)) + y[1];
    }
    return xx;
}
fn xw(y: ptr c_long) -> c_long {
    var xx: c_long = 0 as c_long;
    unsafe {
        xx = ((*y) & (65535 as c_long)) + y[1];
    }
    return xx;
}
fn yb(y: ptr c_short) -> c_short {
    var xx: c_short = 0 as c_short;
    unsafe {
        xx = (((*y) as i32) & 255) as c_short + y[1];
    }
    return xx;
}
fn main() -> i32 {
    var y: [2]c_long = [(0 - 1) as c_long, 16000 as c_long];
    var yw: [2]c_short = [(0 - 1) as c_short, 16000 as c_short];
    if (xb((&y[0]) as ptr c_long) != (16255 as c_long) || xw((&y[0]) as ptr c_long) != (81535 as c_long) || yb((&yw[0]) as ptr c_short) != (16255 as c_short)) {
        abort();
    }
    exit(0);
    return 0;
}
