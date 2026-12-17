// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990625-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the __USE_STRING_INLINES define is dropped; strcpy comes
// c-note: from cinclude string.h. test is renamed test_fn (prelude
// c-note: name collision). while((s=a)) is sequenced explicitly.
use strtab = cinclude("string.h");
fn test_fn() -> void {
    var p: ptr c_char = null;
    var a: ptr c_char = null;
    var s: ptr const c_char = null;
    while (true) {
        unsafe {
            s = a as ptr const c_char;
        }
        if (s == null) {
            break;
        }
        var r1: ptr c_char = strtab.strcpy(p, "/");
        p = strtab.strcpy(r1, s);
    }
}
