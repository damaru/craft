// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-ret-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((packed)) on the fields is dropped (the test
// c-note: only stores and reads the two values, no layout assertion).
struct three_byte_t { a: c_uchar, b: c_ushort }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> c_uchar {
    return 0xab as c_uchar;
}
fn g() -> c_ushort {
    return 0x1234 as c_ushort;
}
fn main() -> i32 {
    var three_byte: three_byte_t = three_byte_t { a: 0 as c_uchar, b: 0 as c_ushort };
    three_byte.a = f();
    three_byte.b = g();
    if (three_byte.a != (0xab as c_uchar) || three_byte.b != (0x1234 as c_ushort)) {
        abort();
    }
    exit(0);
    return 0;
}
