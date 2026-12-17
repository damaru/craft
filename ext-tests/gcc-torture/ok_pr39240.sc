// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr39240.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile is dropped and the never-written l1..l6 globals
// c-note: are const; (unsigned T)-4 initializers are spelled with
// c-note: explicit casts from (0 - 4). __attribute__((noinline)) is
// c-note: dropped; every narrowing/widening conversion uses as.
extern "C" {
    fn abort() -> void;
}
const l1: c_ulong = ((0 - 4) as c_uint) as c_ulong;
const l2: c_ulong = ((0 - 4) as c_ushort) as c_ulong;
const l3: c_ulong = ((0 - 4) as c_uchar) as c_ulong;
const l4: c_ulong = ((0 - 4) as i32) as c_ulong;
const l5: c_ulong = ((0 - 4) as c_short) as c_ulong;
const l6: c_ulong = ((0 - 4) as c_schar) as c_ulong;
fn foo1(x: i32) -> i32 {
    return x;
}
fn bar1(x: i32) -> c_uint {
    return foo1(x + 6) as c_uint;
}
fn foo2(x: i32) -> c_short {
    return x as c_short;
}
fn bar2(x: i32) -> c_ushort {
    return foo2(x + 6) as c_ushort;
}
fn foo3(x: i32) -> c_schar {
    return x as c_schar;
}
fn bar3(x: i32) -> c_uchar {
    return foo3(x + 6) as c_uchar;
}
fn foo4(x: c_uint) -> c_uint {
    return x;
}
fn bar4(x: i32) -> i32 {
    return foo4((x + 6) as c_uint) as i32;
}
fn foo5(x: c_ushort) -> c_ushort {
    return x;
}
fn bar5(x: i32) -> c_short {
    return foo5((x + 6) as c_ushort) as c_short;
}
fn foo6(x: c_uchar) -> c_uchar {
    return x;
}
fn bar6(x: i32) -> c_schar {
    return foo6((x + 6) as c_uchar) as c_schar;
}
fn main() -> i32 {
    if ((bar1(0 - 10) as c_ulong) != l1) {
        abort();
    }
    if ((bar2(0 - 10) as c_ulong) != l2) {
        abort();
    }
    if ((bar3(0 - 10) as c_ulong) != l3) {
        abort();
    }
    if ((bar4(0 - 10) as c_ulong) != l4) {
        abort();
    }
    if ((bar5(0 - 10) as c_ulong) != l5) {
        abort();
    }
    if ((bar6(0 - 10) as c_ulong) != l6) {
        abort();
    }
    return 0;
}
