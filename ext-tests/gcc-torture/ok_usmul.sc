// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/usmul.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; short/unsigned short
// c-note: become c_short/c_ushort and the product is computed in i32
// c-note: (C integer promotion) with explicit as conversions.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(x: c_short, y: c_ushort) -> i32 {
    return (x as i32) * (y as i32);
}
fn bar(x: c_ushort, y: c_short) -> i32 {
    return (x as i32) * (y as i32);
}
fn main() -> i32 {
    if (foo((0 - 2) as c_short, 0xffff as c_ushort) != (0 - 131070)) {
        abort();
    }
    if (foo(2 as c_short, 0xffff as c_ushort) != 131070) {
        abort();
    }
    if (foo((0 - 32768) as c_short, 0x8000 as c_ushort) != (0 - 1073741824)) {
        abort();
    }
    if (foo(32767 as c_short, 0x8000 as c_ushort) != 1073709056) {
        abort();
    }
    if (bar(0xffff as c_ushort, (0 - 2) as c_short) != (0 - 131070)) {
        abort();
    }
    if (bar(0xffff as c_ushort, 2 as c_short) != 131070) {
        abort();
    }
    if (bar(0x8000 as c_ushort, (0 - 32768) as c_short) != (0 - 1073741824)) {
        abort();
    }
    if (bar(0x8000 as c_ushort, 32767 as c_short) != 1073709056) {
        abort();
    }
    exit(0);
    return 0;
}
