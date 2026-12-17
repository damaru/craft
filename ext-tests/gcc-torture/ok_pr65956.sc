// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65956.c
// tags: portable c99 needs-libc gcc-ext
// c-note: struct A is renamed A_s, global v is gv, the whole of
// c-note: fn1/fn2 is in unsafe (they form/compare addresses of gv
// c-note: elements); the empty asm in fn2 is dropped; the &&
// c-note: short-circuit is sequenced; switch on x[0] becomes match
// c-note: on the char as i32 (124 is '|'); the fall-through from
// c-note: case 219 repeats the 220 call (foo with "-" as in C);
// c-note: bar falls off the end in C, here it returns 0; noinline
// c-note: attributes dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct A_s { a: ptr c_char, b: i32, c: c_longlong }
var gv: [3]c_char = [0 as c_char, ..];
fn fn1(x: ptr c_char, y: ptr c_char) -> void {
    unsafe {
        var e1: ptr c_char = (&gv[1]) as ptr c_char;
        var e2: ptr c_char = (&gv[2]) as ptr c_char;
        if (x != e1 || y != e2) {
            abort();
        }
        var cur: i32 = gv[1] as i32;
        gv[1] = ((cur + 1) as c_char);
    }
}
fn fn2(x: ptr c_char) -> i32 {
    var rv: i32 = 0;
    unsafe {
        var e0: ptr c_char = (&gv[0]) as ptr c_char;
        if (x == e0) {
            rv = 1;
        }
    }
    return rv;
}
fn fn3(x: ptr const c_char) -> void {
    var xp: ptr const c_char = x;
    unsafe {
        if (xp[0] != (0 as c_char)) {
            abort();
        }
    }
}
fn foo_fn(x: ptr const c_char, y: A_s, z: A_s) -> A_s {
    var r: A_s = A_s { a: null, b: 0, c: 0 as c_longlong };
    if (y.b != 0 && z.b != 0) {
        var yb: i32 = fn2(y.a);
        var zb: i32 = 0;
        if (yb != 0) {
            zb = fn2(z.a);
        }
        if (yb != 0 && zb != 0) {
            var xp: ptr const c_char = x;
            var first: c_char = 0 as c_char;
            unsafe {
                first = xp[0];
            }
            match (first as i32) {
                124 => {
                }
                default => {
                    fn3(x);
                }
            }
        }
        fn1(y.a, z.a);
    }
    return r;
}
fn bar_fn(x: i32, y: ptr A_s) -> i32 {
    var plusarr: [2]c_char = ['+' as c_char, 0 as c_char];
    var minusarr: [2]c_char = ['-' as c_char, 0 as c_char];
    var yp: ptr A_s = y;
    var yv: A_s = A_s { a: null, b: 0, c: 0 as c_longlong };
    var zv: A_s = A_s { a: null, b: 0, c: 0 as c_longlong };
    unsafe {
        var ybase: ptr A_s = yp - 2;
        yv = *ybase;
        zv = *yp;
    }
    match (x) {
        219 => {
            foo_fn((&plusarr[0]) as ptr const c_char, yv, zv);
            foo_fn((&minusarr[0]) as ptr const c_char, yv, zv);
        }
        220 => {
            foo_fn((&minusarr[0]) as ptr const c_char, yv, zv);
        }
        default => {
        }
    }
    return 0;
}
fn main() -> i32 {
    var av: [3]A_s = [A_s { a: null, b: 0, c: 0 as c_longlong }, A_s { a: null, b: 0, c: 0 as c_longlong }, A_s { a: null, b: 0, c: 0 as c_longlong }];
    unsafe {
        av[0].a = (&gv[1]) as ptr c_char;
        av[0].b = 1;
        av[0].c = 1 as c_longlong;
        av[2].a = (&gv[2]) as ptr c_char;
        av[2].b = 2;
        av[2].c = 2 as c_longlong;
        var bp: ptr A_s = (&av[0]) as ptr A_s;
        bp = bp + 2;
        bar_fn(220, bp);
        if (gv[1] != (1 as c_char)) {
            abort();
        }
    }
    return 0;
}
