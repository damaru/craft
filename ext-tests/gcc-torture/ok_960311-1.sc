// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960311-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: DEBUG is not defined, so the abort macro and printf branch
// c-note: are dropped (resolved by hand). The count global is
// c-note: accessed inside unsafe; data is a var parameter because
// c-note: b assigns to it.
var count: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn a1() -> void {
    unsafe {
        count += 1;
    }
}
fn b(var data: c_uchar) -> void {
    if ((data & (0x80 as c_uchar)) != (0 as c_uchar)) {
        a1();
    }
    data = data << 1;
    if ((data & (0x80 as c_uchar)) != (0 as c_uchar)) {
        a1();
    }
    data = data << 1;
    if ((data & (0x80 as c_uchar)) != (0 as c_uchar)) {
        a1();
    }
}
fn main() -> i32 {
    unsafe {
        count = 0;
    }
    b((0 as c_uchar));
    unsafe {
        if (count != 0) {
            abort();
        }
        count = 0;
    }
    b((0x80 as c_uchar));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((0x40 as c_uchar));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((0x20 as c_uchar));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((0xc0 as c_uchar));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((0xa0 as c_uchar));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((0x60 as c_uchar));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((0xe0 as c_uchar));
    unsafe {
        if (count != 3) {
            abort();
        }
    }
    exit(0);
    return 0;
}
