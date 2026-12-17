// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr91597.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa/inline dropped; __attribute__((aligned(4))) becomes
// c-note: pragma(align(4)); __builtin_expect dropped (hint only);
// c-note: switch becomes match on enum values spelled E.A/E.B/E.C;
// c-note: pointer-to-integer cast and field read are in unsafe.
extern "C" {
    fn abort() -> void;
}
enum E { A, B, C }
pragma(align(4))
struct S { e: E }
var s: S = S { e: E.C };
fn foo(o: ptr S) -> E {
    var op: ptr S = o;
    var addr: usize = 0;
    var ev: E = E.A;
    unsafe {
        addr = op as usize;
        ev = (*op).e;
    }
    if ((addr & 1) == 0) {
        return ev;
    }
    return E.A;
}
fn bar(o: ptr S) -> i32 {
    return ((foo(o) == E.B) || (foo(o) == E.C)) as i32;
}
fn baz(o: ptr S, d: i32) -> void {
    if (bar(o) == 0) {
        abort();
    }
    if (d > 2) {
        return;
    }
    baz(o, d + 1);
}
fn qux(o: ptr S) -> void {
    var op: ptr S = o;
    var ev: E = E.A;
    unsafe {
        ev = (*op).e;
    }
    match (ev) {
        E.A => { return; }
        E.B => { baz(op, 0); }
        E.C => { baz(op, 0); }
    }
}
fn main() -> i32 {
    var sp: ptr S = null;
    unsafe {
        sp = (&s) as ptr S;
    }
    qux(sp);
    return 0;
}
