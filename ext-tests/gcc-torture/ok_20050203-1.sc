// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050203-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the asm("") in bar is an empty barrier and is dropped (bar
// c-note: becomes an empty fn); noinline attributes are dropped; the
// c-note: *p write in foo is inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr c_uchar) -> void {
    unsafe {
        *p = 0x81 as c_uchar;
    }
}
fn bar(x: i32) -> void {
}
fn main() -> i32 {
    var b: c_uchar = 0 as c_uchar;
    foo((&b) as ptr c_uchar);
    if ((b & (0x80 as c_uchar)) != (0 as c_uchar)) {
        bar((b & (0x7f as c_uchar)) as i32);
        exit(0);
    } else {
        bar((b & (1 as c_uchar)) as i32);
        abort();
    }
    return 0;
}
