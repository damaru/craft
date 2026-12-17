// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42025-1.c
// tags: portable c89
// c-note: Ptr becomes a ptr void alias. The anonymous union member
// c-note: gets the name Au. Field access through p is inside unsafe.
type Ptr = ptr void;
union Au {
    p: Ptr,
    q: ptr c_char
}
struct A {
    i: i32,
    u: Au
}
fn foo(p: ptr A, q: ptr c_char) -> void {
    var iv: i32 = 0;
    unsafe {
        iv = (*p).i;
    }
    if (iv != 0) {
        unsafe {
            (*p).u.p = null;
        }
    } else {
        unsafe {
            (*p).u.q = q;
        }
    }
}
fn bar(p: ptr A, q: ptr c_char) -> void {
    foo(p, q);
}
