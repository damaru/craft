// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030717-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_memset(&b, 0, sizeof(b)) becomes a zero-filled struct
// c-note: initializer; static dropped; ternary in foo becomes if; do-while
// c-note: becomes while true with a break at the same condition; pointer
// c-note: field/array accesses and C arithmetic conversions are inside
// c-note: unsafe and explicit.
struct A {
    a1: c_ushort,
    a2: c_ulong,
}
struct B {
    b1: i32,
    b2: i32,
    b3: i32,
    b4: i32,
    b5: i32,
}
struct C {
    c1: [1]B,
    c2: i32,
    c3: i32,
}
fn foo(x: i32) -> i32 {
    if (x < 0) {
        return -x;
    }
    return x;
}
fn bar(x: ptr C, y: ptr A) -> i32 {
    unsafe {
        var a: i32 = (*x).c3;
        var b: i32 = (((*y).a1) as i32) >> 9;
        var c: c_ulong = (*y).a2;
        var d: i32 = a;
        var e: c_ulong = 0;
        var f: c_ulong = foo((c - ((*x).c1[d].b4 as c_ulong)) as i32) as c_ulong;
        while (true) {
            if (d <= 0) {
                d = (*x).c2;
            }
            d -= 1;
            e = foo((c - ((*x).c1[d].b4 as c_ulong)) as i32) as c_ulong;
            if (e < f) {
                a = d;
            }
            if (d == (*x).c3) {
                break;
            }
        }
        (*x).c1[a].b4 = (c + (b as c_ulong)) as i32;
        return a;
    }
}
fn main() -> i32 {
    var a: A = A { a1: 0, a2: 0 };
    var b: C = C { c1: [B { b1: 0, b2: 0, b3: 0, b4: 0, b5: 0 }], c2: 0, c3: 0 };
    a.a1 = 512;
    a.a2 = 4242;
    b.c1[0].b3 = 424242;
    b.c2 = 1;
    var c: i32 = 0;
    c = bar((&b) as ptr C, (&a) as ptr A);
    return 0;
}
