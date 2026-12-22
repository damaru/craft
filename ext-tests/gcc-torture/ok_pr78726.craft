// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78726.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; the asm volatile memory barrier in main
// c-note: is dropped; the __SIZEOF_INT__/__CHAR_BIT__ guard is resolved
// c-note: by hand (false here); arithmetic is done in u32 (1023094746 and
// c-note: 799092689 fit i32 but not the c_uint literal range); globals in
// c-note: unsafe.
var b: c_uchar = 36 as c_uchar;
var c: c_uchar = 173 as c_uchar;
var d: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        var au: u32 = ~(b as u32);
        var cu: u32 = c as u32;
        var kk: u32 = 1023094746 as u32;
        var du: u32 = au * cu * cu + kk * au;
        d = du as c_uint;
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if ((d as u32) != (799092689 as u32)) {
            abort();
        }
    }
    return 0;
}
