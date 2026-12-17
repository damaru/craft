// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr52129.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped.
// c-note: global t is renamed gt; addresses of its fields are taken
// c-note: inside unsafe. &u->a[t] is written &((*u).a[t]).
struct S_s { p: ptr void, q: c_uint }
struct T_s { a: [64]c_char, b: [64]c_char }
var gt: T_s = T_s { a: [0 as c_char, ..], b: [0 as c_char, ..] };
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr void, s: S_s, y: ptr void, z: ptr void) -> i32 {
    unsafe {
        var ea: ptr void = (&gt.a[2]) as ptr void;
        var eb: ptr void = (&gt.b[5]) as ptr void;
        var ea17: ptr void = (&gt.a[17]) as ptr void;
        var eb17: ptr void = (&gt.b[17]) as ptr void;
        if (x != ea || s.p != eb || s.q != (27 as c_uint) || y != ea17 || z != eb17) {
            abort();
        }
    }
    return 29;
}
fn bar_fn(x: ptr void, y: ptr void, z: ptr void, s: S_s, t: i32, u: ptr T_s) -> i32 {
    unsafe {
        var pa17: ptr void = (&((*u).a[t as usize])) as ptr void;
        var pb17: ptr void = (&((*u).b[t as usize])) as ptr void;
        return foo(x, s, pa17, pb17);
    }
}
fn main() -> i32 {
    var s: S_s = S_s { p: null, q: 27 as c_uint };
    var pa2: ptr void = null;
    var pb5: ptr void = null;
    var pt: ptr T_s = null;
    unsafe {
        pa2 = (&gt.a[2]) as ptr void;
        pb5 = (&gt.b[5]) as ptr void;
        pt = (&gt) as ptr T_s;
    }
    s.p = pb5;
    if (bar_fn(pa2, null, null, s, 17, pt) != 29) {
        abort();
    }
    return 0;
}
