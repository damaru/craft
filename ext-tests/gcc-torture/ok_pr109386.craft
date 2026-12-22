// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr109386.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_fabsf is written directly; __builtin_isinf
// c-note: is rewritten over the f32 bit pattern via a union;
// c-note: __builtin_inff/__builtin_nanf("") build the values
// c-note: from their bit patterns. __builtin_abort becomes
// c-note: abort; the missing return in main is added.
union U32b {
    f: f32,
    u: u32
}
extern "C" {
    fn abort() -> void;
}
fn isinf32(v: f32) -> bool {
    var u: U32b = U32b { f: 0.0 };
    var bits: u32 = 0 as u32;
    unsafe {
        u.f = v;
        bits = u.u;
    }
    return ((bits & (0x7f800000 as u32)) == (0x7f800000 as u32)) && ((bits & (0x007fffff as u32)) == (0 as u32));
}
fn fabs32(x: f32) -> f32 {
    if (x < 0.0) {
        return 0.0 - x;
    }
    return x;
}
fn inff32() -> f32 {
    var u: U32b = U32b { f: 0.0 };
    unsafe {
        u.u = 0x7f800000;
        return u.f;
    }
}
fn nanf32() -> f32 {
    var u: U32b = U32b { f: 0.0 };
    unsafe {
        u.u = 0x7fc00000;
        return u.f;
    }
}
fn foo_fn(x: f32, y: f32) -> f32 {
    var u: f32 = fabs32(x);
    var v: f32 = fabs32(y);
    if (!(u >= v)) {
        if (isinf32(v)) {
            return v;
        }
        if (isinf32(u)) {
            return u;
        }
    }
    return 42.0;
}
fn main() -> i32 {
    if (!isinf32(foo_fn(inff32(), nanf32()))) {
        abort();
    }
    return 0;
}
