// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920529-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: K&R definition normalised (a and b are unsigned short*).
// c-note: __builtin_abort is rewritten as libc abort via cinclude.
// c-note: qn is uninitialised in C and zero-initialised here. The var
// c-note: parameter a is stepped by += 0 as in C. All pointer indexing
// c-note: and dereference are inside unsafe.
use lib = cinclude("stdlib.h");
fn f(var a: ptr c_ushort, b: ptr c_ushort, m: i32, n: i32) -> void {
    var acc: c_ulong = 0;
    var qn: i32 = 0;
    lib.abort();
    unsafe {
        acc = a[m - 1] as c_ulong;
        a = a + 0;
    }
    for (var j: i32 = qn - 1; j >= 0; j -= 1) {
        unsafe {
            acc = (acc << 16) | (a[j] as c_ulong);
            acc = acc % ((*b) as c_ulong);
        }
    }
}
