// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49161.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped; the switch/goto
// c-note: shape is rewritten as match dispatching to a shared tail
// c-note: helper (the l4 block: bar(0), conditional bar(1),
// c-note: conditional bar(-1), bar(2)); x != c++ in bar is sequenced
// c-note: as save old c, increment c, then compare; c is a var
// c-note: global accessed inside unsafe.
var c: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn bar(x: i32) -> void {
    var old: i32 = 0;
    unsafe {
        old = c;
        c += 1;
    }
    if (x != old) {
        abort();
    }
}
fn tail(x: i32) -> void {
    bar(0);
    if (x != 4) {
        bar(1);
    }
    if (x != 3) {
        bar(-1);
    }
    bar(2);
}
fn foo(x: i32) -> void {
    match (x) {
        3 => { tail(x); }
        4 => { tail(x); }
        6 => {
            bar(-1);
            tail(x);
        }
        default => { }
    }
}
fn main() -> i32 {
    foo(3);
    unsafe {
        if (c != 3) {
            abort();
        }
    }
    return 0;
}
