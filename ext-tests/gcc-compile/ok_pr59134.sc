// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59134.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the type name str is renamed str_s (str is a SafeC
// c-note: primitive type name). The packed attribute is dropped
// c-note: and the flexible arr[0] is widened to [1]i32 (a [0]
// c-note: member cannot be indexed). The malloc attribute is
// c-note: dropped; malloc comes from cinclude stdlib.h. The cast
// c-note: of its result and the arr store are inside unsafe.
struct str_s {
    pad: c_char,
    arr: [1]i32
}
use sl = cinclude("stdlib.h");
fn foo() -> ptr str_s {
    var raw: ptr void = sl.malloc(sizeof(str_s) + sizeof(i32));
    var s: ptr str_s = null;
    unsafe {
        s = raw as ptr str_s;
        (*s).arr[0] = 0x12345678;
    }
    return s;
}
