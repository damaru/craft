// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61673.c
// tags: portable c89 needs-libc gcc-ext
// c-note: global e is renamed ge and accessed in unsafe; the 0x87
// c-note: char constant is written -121 (same signed char value);
// c-note: noinline/noclone attributes are dropped; __builtin_abort
// c-note: becomes abort; x[0] reads go through a local pointer copy
// c-note: in unsafe. Locals c in foo/baz are renamed cv.
extern "C" {
    fn abort() -> void;
}
var ge: c_char = 0;
fn bar(x: c_char) -> void {
    if (x != (84 as c_char) && x != (-121 as c_char)) {
        abort();
    }
}
fn foo(x: ptr c_char) -> void {
    var xp: ptr c_char = x;
    var d: c_char = 0;
    var cv: i32 = 0;
    unsafe {
        d = *xp;
        cv = d as i32;
        if (!((cv >= 0) && (cv <= 127))) {
            ge = d;
        }
    }
    bar(d);
}
fn baz(x: ptr c_char) -> void {
    var xp: ptr c_char = x;
    var d: c_char = 0;
    var cv: i32 = 0;
    unsafe {
        d = *xp;
        cv = d as i32;
        if (!((cv >= 0) && (cv <= 127))) {
            ge = d;
        }
    }
}
fn main() -> i32 {
    var carr: [2]c_char = [84 as c_char, -121 as c_char];
    unsafe {
        ge = 33 as c_char;
    }
    foo((&carr[0]) as ptr c_char);
    unsafe {
        if (ge != (33 as c_char)) {
            abort();
        }
        var p1: ptr c_char = (&carr[0]) as ptr c_char;
        p1 = p1 + 1;
        foo(p1);
        if (ge != (-121 as c_char)) {
            abort();
        }
        ge = 33 as c_char;
    }
    baz((&carr[0]) as ptr c_char);
    unsafe {
        if (ge != (33 as c_char)) {
            abort();
        }
        var p2: ptr c_char = (&carr[0]) as ptr c_char;
        p2 = p2 + 1;
        baz(p2);
        if (ge != (-121 as c_char)) {
            abort();
        }
    }
    return 0;
}
