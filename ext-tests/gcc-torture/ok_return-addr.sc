// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/return-addr.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the NOIPA attribute macro and __UINTPTR_TYPE__ typedef are
// c-note: dropped; the A() assertion macro becomes an explicit null
// c-note: check with abort, and the __builtin_printf pointer dump in
// c-note: test_min_3_phi is dropped (its result is what main checks).
// c-note: Pointer arithmetic and ordering comparisons are in unsafe;
// c-note: address-taken locals are zero-initialised as SafeC requires.
extern "C" {
    fn abort() -> void;
}
fn get_max_2(p: ptr c_char) -> ptr c_char {
    var r: ptr c_char = null;
    unsafe {
        r = p + 1;
    }
    return r;
}
fn get_max_3(p: ptr c_char, q: ptr c_char) -> ptr c_char {
    var r: ptr c_char = null;
    unsafe {
        if (p < q) {
            r = q + 1;
        } else {
            r = p + 1;
        }
    }
    return r;
}
fn get_min_2(p: ptr c_char) -> ptr c_char {
    var r: ptr c_char = null;
    unsafe {
        r = p - 1;
    }
    return r;
}
fn get_min_3(p: ptr c_char, q: ptr c_char) -> ptr c_char {
    var r: ptr c_char = null;
    unsafe {
        if (p < q) {
            r = p - 1;
        } else {
            r = q - 1;
        }
    }
    return r;
}
fn test_max_2() -> ptr void {
    var c: c_char = 0;
    var p: ptr c_char = null;
    var q: ptr void = null;
    unsafe {
        p = get_max_2((&c) as ptr c_char);
        if (p > (&c) as ptr c_char) {
            q = p as ptr void;
        } else {
            q = (&c) as ptr void;
        }
    }
    return q;
}
fn test_max_3() -> ptr void {
    var c: c_char = 0;
    var d: c_char = 0;
    var p: ptr c_char = null;
    var q: ptr void = null;
    unsafe {
        p = get_max_3((&c) as ptr c_char, (&d) as ptr c_char);
        if (p < (&c) as ptr c_char) {
            if ((&c) as ptr c_char < (&d) as ptr c_char) {
                q = (&d) as ptr void;
            } else {
                q = (&c) as ptr void;
            }
        } else {
            q = p as ptr void;
        }
    }
    return q;
}
fn test_min_2() -> ptr void {
    var c: c_char = 0;
    var p: ptr c_char = null;
    var q: ptr void = null;
    unsafe {
        p = get_min_2((&c) as ptr c_char);
        if (p < (&c) as ptr c_char) {
            q = p as ptr void;
        } else {
            q = (&c) as ptr void;
        }
    }
    return q;
}
fn test_min_3() -> ptr void {
    var c: c_char = 0;
    var d: c_char = 0;
    var p: ptr c_char = null;
    var q: ptr void = null;
    unsafe {
        p = get_min_3((&c) as ptr c_char, (&d) as ptr c_char);
        if (p > (&c) as ptr c_char) {
            if ((&c) as ptr c_char > (&d) as ptr c_char) {
                q = (&d) as ptr void;
            } else {
                q = (&c) as ptr void;
            }
        } else {
            q = p as ptr void;
        }
    }
    return q;
}
fn test_min_3_phi(i: i32) -> ptr void {
    var a: c_char = 0;
    var b: c_char = 0;
    var p2: ptr c_char = null;
    var p3: ptr c_char = null;
    var p4: ptr c_char = null;
    var p5: ptr c_char = null;
    unsafe {
        p2 = get_min_3((&a) as ptr c_char, (&b) as ptr c_char);
        p3 = get_min_3((&a) as ptr c_char, (&b) as ptr c_char);
        if (p2 < (&a) as ptr c_char) {
            p4 = p2;
        } else {
            p4 = (&a) as ptr c_char;
        }
        if (p3 < (&b) as ptr c_char) {
            p5 = p3;
        } else {
            p5 = (&b) as ptr c_char;
        }
    }
    if (i == 1) {
        unsafe {
            return p4 as ptr void;
        }
    }
    unsafe {
        return p5 as ptr void;
    }
}
fn main() -> i32 {
    if (test_max_2() == null) {
        abort();
    }
    if (test_max_3() == null) {
        abort();
    }
    if (test_min_2() == null) {
        abort();
    }
    if (test_min_3() == null) {
        abort();
    }
    if (test_min_3_phi(0) == null) {
        abort();
    }
    return 0;
}
