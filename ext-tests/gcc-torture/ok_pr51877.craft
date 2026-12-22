// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr51877.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped.
// c-note: globals a/b are renamed ga/gb_g; the static counter in bar
// c-note: becomes file-scope gn. __builtin_memset(r.b, 0, sizeof r.b)
// c-note: is written as an element loop. The empty asm volatile in baz
// c-note: is a barrier and is dropped (baz is empty). Global struct
// c-note: assignments and the *x store are inside unsafe.
struct A_s { a: i32, b: [32]c_char }
var ga: A_s = A_s { a: 0, b: [0 as c_char, ..] };
var gb_g: A_s = A_s { a: 0, b: [0 as c_char, ..] };
var gn: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn bar_fn(x: i32) -> A_s {
    var r: A_s = A_s { a: 0, b: [0 as c_char, ..] };
    unsafe {
        gn = gn + 1;
        r.a = gn;
    }
    for (var k: i32 = 0; k < 32; k += 1) {
        r.b[k as usize] = 0 as c_char;
    }
    r.b[0] = x as c_char;
    return r;
}
fn baz() -> void {
}
fn foo(x: ptr A_s, y: i32) -> void {
    if (y == 6) {
        unsafe {
            ga = bar_fn(7);
        }
    } else {
        unsafe {
            *x = bar_fn(7);
        }
    }
    baz();
}
fn main() -> i32 {
    unsafe {
        ga = bar_fn(3);
        gb_g = bar_fn(4);
    }
    var av1: A_s = A_s { a: 0, b: [0 as c_char, ..] };
    var bv1: A_s = A_s { a: 0, b: [0 as c_char, ..] };
    unsafe {
        av1 = ga;
        bv1 = gb_g;
    }
    if (av1.a != 1 || (av1.b[0] as i32) != 3 || bv1.a != 2 || (bv1.b[0] as i32) != 4) {
        abort();
    }
    var bp: ptr A_s = null;
    unsafe {
        bp = (&gb_g) as ptr A_s;
    }
    foo(bp, 0);
    var av2: A_s = A_s { a: 0, b: [0 as c_char, ..] };
    var bv2: A_s = A_s { a: 0, b: [0 as c_char, ..] };
    unsafe {
        av2 = ga;
        bv2 = gb_g;
    }
    if (av2.a != 1 || (av2.b[0] as i32) != 3 || bv2.a != 3 || (bv2.b[0] as i32) != 7) {
        abort();
    }
    foo(bp, 6);
    var av3: A_s = A_s { a: 0, b: [0 as c_char, ..] };
    var bv3: A_s = A_s { a: 0, b: [0 as c_char, ..] };
    unsafe {
        av3 = ga;
        bv3 = gb_g;
    }
    if (av3.a != 4 || (av3.b[0] as i32) != 7 || bv3.a != 3 || (bv3.b[0] as i32) != 7) {
        abort();
    }
    return 0;
}
