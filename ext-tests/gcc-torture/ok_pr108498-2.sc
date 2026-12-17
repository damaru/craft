// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr108498-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the bit-fields in S/T are rewritten as plain c_uint
// c-note: fields: the test only observes field values (and the
// c-note: U/V char arrays), and with plain fields the assignments
// c-note: in foo/bar/baz still leave the neighbouring fields at
// c-note: the values checked in main. __builtin_memset(&s, 0, ..)
// c-note: becomes a zero struct assignment; __builtin_memcmp over
// c-note: the 16 chars becomes the elementwise arr_eq16; the
// c-note: char-bit/int-size guard is dropped (8/4 on this
// c-note: target). Structs U/V/S/T become U_s/V_s/S_s/T_s and
// c-note: their field c becomes cc.
struct U_s {
    c: [16]c_char
}
struct V_s {
    c: [16]c_char
}
struct S_s {
    a: c_uint,
    b: c_uint,
    cc: c_uint,
    d: U_s,
    e: c_uint,
    f: V_s,
    g: c_uint,
    h: c_uint
}
struct T_s {
    a: c_uint,
    b: c_uint,
    cc: c_uint,
    d: U_s,
    e: c_uint,
    f: V_s,
    g: c_uint,
    h: c_uint
}
extern "C" {
    fn abort() -> void;
}
fn arr_eq16(a: [16]c_char, b: [16]c_char) -> bool {
    for (var i: i32 = 0; i < 16; i += 1) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}
fn foo_fn(p: ptr S_s) -> void {
    const dead_u: u32 = 0xdeadbeef;
    unsafe {
        (*p).b = 231 as c_uint;
        (*p).cc = 42 as c_uint;
        (*p).d = U_s { c: [97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 0] };
        (*p).e = dead_u as c_uint;
        (*p).f = V_s { c: [65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 0] };
    }
}
fn bar_fn(p: ptr S_s) -> void {
    const dead_u: u32 = 0xdeadbeef;
    unsafe {
        (*p).b = 231 as c_uint;
        (*p).cc = 42 as c_uint;
        (*p).d = U_s { c: [97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 0] };
        (*p).e = dead_u as c_uint;
        (*p).f = V_s { c: [65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 0] };
        (*p).g = 12 as c_uint;
    }
}
fn baz_fn(p: ptr T_s) -> void {
    const dead_u: u32 = 0xdeadbeef;
    unsafe {
        (*p).cc = 42 as c_uint;
        (*p).d = U_s { c: [97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 0] };
        (*p).e = dead_u as c_uint;
        (*p).f = V_s { c: [65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 0] };
        (*p).g = 12 as c_uint;
    }
}
fn main() -> i32 {
    const dead_u: u32 = 0xdeadbeef;
    const hmax_u: u32 = 134217727;
    var low_arr: [16]c_char = [97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 0];
    var up_arr: [16]c_char = [65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 0];
    var s: S_s = S_s { a: 0 as c_uint };
    var t: T_s = T_s { a: 0 as c_uint };
    foo_fn((&s) as ptr S_s);
    if (s.a != (0 as c_uint) || s.b != (231 as c_uint) || s.cc != (42 as c_uint) || !arr_eq16(s.d.c, low_arr) || s.e != (dead_u as c_uint) || !arr_eq16(s.f.c, up_arr) || s.g != (0 as c_uint) || s.h != (0 as c_uint)) {
        abort();
    }
    s = S_s { a: 0 as c_uint };
    s.a = 7 as c_uint;
    s.g = 31 as c_uint;
    s.h = hmax_u as c_uint;
    foo_fn((&s) as ptr S_s);
    if (s.a != (7 as c_uint) || s.b != (231 as c_uint) || s.cc != (42 as c_uint) || !arr_eq16(s.d.c, low_arr) || s.e != (dead_u as c_uint) || !arr_eq16(s.f.c, up_arr) || s.g != (31 as c_uint) || s.h != (hmax_u as c_uint)) {
        abort();
    }
    s = S_s { a: 0 as c_uint };
    bar_fn((&s) as ptr S_s);
    if (s.a != (0 as c_uint) || s.b != (231 as c_uint) || s.cc != (42 as c_uint) || !arr_eq16(s.d.c, low_arr) || s.e != (dead_u as c_uint) || !arr_eq16(s.f.c, up_arr) || s.g != (12 as c_uint) || s.h != (0 as c_uint)) {
        abort();
    }
    s = S_s { a: 0 as c_uint };
    s.a = 7 as c_uint;
    s.g = 31 as c_uint;
    s.h = hmax_u as c_uint;
    bar_fn((&s) as ptr S_s);
    if (s.a != (7 as c_uint) || s.b != (231 as c_uint) || s.cc != (42 as c_uint) || !arr_eq16(s.d.c, low_arr) || s.e != (dead_u as c_uint) || !arr_eq16(s.f.c, up_arr) || s.g != (31 as c_uint) || s.h != (hmax_u as c_uint)) {
        abort();
    }
    baz_fn((&t) as ptr T_s);
    if (t.a != (0 as c_uint) || t.b != (0 as c_uint) || t.cc != (42 as c_uint) || !arr_eq16(t.d.c, low_arr) || t.e != (dead_u as c_uint) || !arr_eq16(t.f.c, up_arr) || t.g != (12 as c_uint) || t.h != (0 as c_uint)) {
        abort();
    }
    s = S_s { a: 0 as c_uint };
    t.a = 7 as c_uint;
    t.b = 255 as c_uint;
    t.g = 31 as c_uint;
    t.h = hmax_u as c_uint;
    baz_fn((&t) as ptr T_s);
    if (t.a != (7 as c_uint) || t.b != (255 as c_uint) || t.cc != (42 as c_uint) || !arr_eq16(t.d.c, low_arr) || t.e != (dead_u as c_uint) || !arr_eq16(t.f.c, up_arr) || t.g != (12 as c_uint) || t.h != (hmax_u as c_uint)) {
        abort();
    }
    return 0;
}
