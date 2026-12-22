// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960311-3.c
// tags: portable c89 needs-libc needs-cpp
// c-note: DEBUG is not defined, so the abort macro and printf branch
// c-note: are dropped (resolved by hand). The count global is
// c-note: accessed inside unsafe; data is a var parameter because
// c-note: b assigns to it. Constants above i32 max are composed
// c-note: from 16-bit chunks (32768 * 65536 etc.) because large
// c-note: literals are rejected for c_ulong.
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
fn b(var data: c_ulong) -> void {
    var m: c_ulong = (32768 as c_ulong) * (65536 as c_ulong);
    if ((data & m) != (0 as c_ulong)) {
        a1();
    }
    data = data << 1;
    if ((data & m) != (0 as c_ulong)) {
        a1();
    }
    data = data << 1;
    if ((data & m) != (0 as c_ulong)) {
        a1();
    }
}
fn main() -> i32 {
    unsafe {
        count = 0;
    }
    b((0 as c_ulong));
    unsafe {
        if (count != 0) {
            abort();
        }
        count = 0;
    }
    b((32768 as c_ulong) * (65536 as c_ulong));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((16384 as c_ulong) * (65536 as c_ulong));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((8192 as c_ulong) * (65536 as c_ulong));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((49152 as c_ulong) * (65536 as c_ulong));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((40960 as c_ulong) * (65536 as c_ulong));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((24576 as c_ulong) * (65536 as c_ulong));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((57344 as c_ulong) * (65536 as c_ulong));
    unsafe {
        if (count != 3) {
            abort();
        }
    }
    exit(0);
    return 0;
}
