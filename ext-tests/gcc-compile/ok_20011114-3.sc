// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011114-3.c
// tags: portable c89
// c-note: the typedef struct C is spelled struct C_s. foo/bar are
// c-note: extern "C" declarations. The assignment in the while
// c-note: condition is sequenced; switch becomes match. b points at the
// c-note: global x, formed inside unsafe; field reads are in unsafe.
struct C_s {
    s: i32,
    t: i32
}
var x: C_s = C_s {};
extern "C" {
    fn foo() -> i32;
    fn bar(v: i32) -> void;
}
fn baz() -> i32 {
    var a: i32 = 0;
    var c: i32 = 0;
    var d: i32 = 0;
    var b: ptr C_s = null;
    unsafe {
        b = (&x) as ptr C_s;
    }
    while (true) {
        c = foo();
        if (c == 0) {
            break;
        }
        match (c) {
            23 => { bar(1); }
            default => { }
        }
    }
    var bs: i32 = 0;
    var bt: i32 = 0;
    unsafe {
        bs = (*b).s;
        bt = (*b).t;
    }
    if (a == 0 || ((a & 1) != 0)) {
        if (bs != 0) {
            if (a != 0) {
                bar(1);
            } else {
                a = 16;
            }
        } else if (bt != 0) {
            if (a != 0) {
                bar(1);
            } else {
                a = 32;
            }
        }
    }
    if (d != 0 && ((a & ~127) != 0)) {
        bar(2);
    }
    return 0;
}
