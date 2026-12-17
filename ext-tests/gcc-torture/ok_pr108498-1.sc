// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr108498-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the bit-fields in B/C are rewritten as plain c_uchar
// c-note: fields (every assigned value fits its C bit-field
// c-note: width, and only c6/c9 are observed); the empty asm
// c-note: barriers are dropped and __builtin_memset becomes
// c-note: memset. Uninitialized locals are zero-initialized;
// c-note: the B array in qux is built with baz_fn(bar_fn(..))
// c-note: then its b1 fields are set as in C. Structs A/B/C
// c-note: become A_s/B_s/C_s.
struct A_s {
    a1: c_schar,
    a2: i32
}
struct B_s {
    b1: A_s,
    b2: c_uchar,
    b3: c_uchar,
    b4: c_uchar,
    b5: c_uchar,
    b6: c_uchar,
    b7: [4]c_uchar
}
struct C_s {
    c1: c_uchar,
    c2: c_char,
    c3: c_schar,
    c4: c_uchar,
    c5: [4]c_uchar,
    c6: c_uchar,
    c7: c_uchar,
    c8: c_uchar,
    c9: c_uchar,
    c10: c_uchar,
    c11: A_s,
    c12: [3]B_s
}
extern "C" {
    fn abort() -> void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
fn foo_fn(a: c_uchar, b: c_uint, cc: i32, d: A_s, e: c_uint, f: B_s, g: B_s, h: B_s) -> C_s {
    var x: C_s = C_s { c1: b as c_uchar, c2: 0 as c_char, c3: cc as c_schar, c4: e as c_uchar, c5: [0, 1, 2, 3], c6: a, c7: 0 as c_uchar, c8: 0 as c_uchar, c9: 7 as c_uchar, c10: 0 as c_uchar, c11: d, c12: [f, g, h] };
    return x;
}
fn bar_fn(a: i32, b: i32) -> A_s {
    var x: A_s = A_s { a1: a as c_schar, a2: b };
    return x;
}
fn baz_fn(b1: A_s) -> B_s {
    var x: B_s = B_s { b1: b1, b2: 0 as c_uchar, b3: 0 as c_uchar, b4: 0 as c_uchar, b5: 0 as c_uchar, b6: 0 as c_uchar, b7: [0, 1, 2, 3] };
    return x;
}
fn qux_fn() -> C_s {
    var a: B_s = baz_fn(bar_fn(0, 0));
    var b_unused: C_s = C_s { c1: 0 as c_uchar };
    var c_arr: [2]B_s = [baz_fn(bar_fn(0, 0)), baz_fn(bar_fn(0, 0))];
    var d: A_s = A_s { a1: 0 as c_schar, a2: 1 };
    c_arr[0].b1.a1 = 0 as c_schar;
    c_arr[0].b1.a2 = 2;
    c_arr[1].b1.a1 = 4 as c_schar;
    c_arr[1].b1.a2 = 8;
    return foo_fn(0 as c_uchar, 2 as c_uint, -1, d, 3 as c_uint, c_arr[0], c_arr[1], a);
}
fn corge_fn(x: ptr C_s) -> void {
    var buf: [1024]c_char = [0, ..];
    unsafe {
        memset((&buf[0]) as ptr void, 0xaa, 1024 as usize);
        memset(x as ptr void, 0x55, sizeof(C_s));
    }
}
fn main() -> i32 {
    var x: C_s = C_s { c1: 0 as c_uchar };
    corge_fn((&x) as ptr C_s);
    x = qux_fn();
    if (x.c6 != (0 as c_uchar) || x.c9 != (7 as c_uchar)) {
        abort();
    }
    return 0;
}
