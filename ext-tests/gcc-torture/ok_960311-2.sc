// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960311-2.c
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
fn b(var data: c_ushort) -> void {
    if ((data & (0x8000 as c_ushort)) != (0 as c_ushort)) {
        a1();
    }
    data = data << 1;
    if ((data & (0x8000 as c_ushort)) != (0 as c_ushort)) {
        a1();
    }
    data = data << 1;
    if ((data & (0x8000 as c_ushort)) != (0 as c_ushort)) {
        a1();
    }
}
fn main() -> i32 {
    unsafe {
        count = 0;
    }
    b((0 as c_ushort));
    unsafe {
        if (count != 0) {
            abort();
        }
        count = 0;
    }
    b((0x8000 as c_ushort));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((0x4000 as c_ushort));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((0x2000 as c_ushort));
    unsafe {
        if (count != 1) {
            abort();
        }
        count = 0;
    }
    b((0xc000 as c_ushort));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((0xa000 as c_ushort));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((0x6000 as c_ushort));
    unsafe {
        if (count != 2) {
            abort();
        }
        count = 0;
    }
    b((0xe000 as c_ushort));
    unsafe {
        if (count != 3) {
            abort();
        }
    }
    exit(0);
    return 0;
}
