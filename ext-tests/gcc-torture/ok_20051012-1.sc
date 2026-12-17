// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20051012-1.c
// tags: portable c89 needs-libc
// c-note: the struct tag type is a reserved word in SafeC and becomes
// c-note: TypeS. The bit-fields b:16 and p:9 are used only as integer
// c-note: packing (the value 8 fits in 9 bits), so they become plain
// c-note: i32/c_uint fields. foo takes no argument in SafeC, so the
// c-note: extra argument t at the C call is dropped. Accesses to the
// c-note: global t are inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct TypeS { a: ptr i32, b: i32, p: c_uint }
var t: TypeS = TypeS { a: null, b: 0, p: 0 as c_uint };
fn foo() -> c_uint {
    unsafe {
        return t.p;
    }
}
fn main() -> i32 {
    unsafe {
        t.p = 8 as c_uint;
    }
    if (foo() != (8 as c_uint)) {
        abort();
    }
    return 0;
}
