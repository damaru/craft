// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20100316-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: Bit-fields precision:10/blah:3 become plain c_uint fields (precision is
// c-note: the only field read and it is set to 0; blah = -1 in 3 bits would be 7
// c-note: but is never read back). noinline/noclone dropped. Global gf accesses in
// c-note: unsafe.
struct Foo { i: i32, precision: c_uint, blah: c_uint }
var gf: Foo = Foo { i: 0, precision: 0 as c_uint, blah: 0 as c_uint };
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr Foo) -> i32 {
    var qp: ptr Foo = p;
    unsafe {
        return ((*qp).precision) as i32;
    }
}
fn main() -> i32 {
    unsafe {
        gf.i = 0 - 1;
        gf.precision = 0 as c_uint;
        gf.blah = 0 as c_uint - 1 as c_uint;
        if (foo((&gf) as ptr Foo) != 0) {
            abort();
        }
    }
    return 0;
}
