// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930325-1.c
// tags: portable c89 gcc-ext
// c-note: the inline keyword is dropped; the typedef becomes a
// c-note: type alias. The stepped parameters are var parameters;
// c-note: *--d = *--s is sequenced as pre-decrement then copy,
// c-note: inside unsafe. f (implicit int) adds a fall-off return.
type uint = c_uint;
fn g(var s: ptr uint, var d: ptr uint, var c: uint) -> void {
    while (c != (0 as uint)) {
        unsafe {
            d = d - 1;
            s = s - 1;
            *d = *s;
        }
        c -= 1;
    }
}
fn f(var p1: ptr uint, var c: uint, p2: ptr uint) -> i32 {
    while (true) {
        var cond: bool = false;
        unsafe {
            cond = (c > (0 as uint)) && ((*p1) == (0 as uint));
        }
        if (!cond) {
            break;
        }
        unsafe {
            p1 = p1 + 1;
        }
        c -= 1;
    }
    if (c == (0 as uint)) {
        return 1;
    }
    g(p2, p1, c);
    return 0;
}
