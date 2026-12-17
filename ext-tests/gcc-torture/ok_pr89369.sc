// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr89369.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the size guard branch is taken (64-bit halves); noipa
// c-note: dropped; pointer field/array accesses go through local
// c-note: pointer copies inside unsafe; large hex constants above
// c-note: i32 max are composed from 16-bit u32 halves (E313).
extern "C" {
    fn abort() -> void;
}
struct S { u: [4]c_uint }
fn foo(out: ptr S, inn: ptr S, shift: i32) -> void {
    var op: ptr S = out;
    var ip: ptr S = inn;
    var th: c_ulonglong = 0 as c_ulonglong;
    var tl: c_ulonglong = 0 as c_ulonglong;
    var oh: c_ulonglong = 0 as c_ulonglong;
    var ol: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        th = (((*ip).u[3] as c_ulonglong) << 32) | ((*ip).u[2] as c_ulonglong);
        tl = (((*ip).u[1] as c_ulonglong) << 32) | ((*ip).u[0] as c_ulonglong);
        oh = th >> (shift * 8);
        ol = tl >> (shift * 8);
        ol |= th << (64 - shift * 8);
        (*op).u[1] = (ol >> 32) as c_uint;
        (*op).u[0] = ol as c_uint;
        (*op).u[3] = (oh >> 32) as c_uint;
        (*op).u[2] = oh as c_uint;
    }
}
fn bar(out: ptr S, inn: ptr S, shift: i32) -> void {
    var op: ptr S = out;
    var ip: ptr S = inn;
    var th: c_ulonglong = 0 as c_ulonglong;
    var tl: c_ulonglong = 0 as c_ulonglong;
    var oh: c_ulonglong = 0 as c_ulonglong;
    var ol: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        th = (((*ip).u[3] as c_ulonglong) << 32) | ((*ip).u[2] as c_ulonglong);
        tl = (((*ip).u[1] as c_ulonglong) << 32) | ((*ip).u[0] as c_ulonglong);
        oh = th << (shift * 8);
        ol = tl << (shift * 8);
        oh |= tl >> (64 - shift * 8);
        (*op).u[1] = (ol >> 32) as c_uint;
        (*op).u[0] = ol as c_uint;
        (*op).u[3] = (oh >> 32) as c_uint;
        (*op).u[2] = oh as c_uint;
    }
}
fn baz(r: ptr S, a: ptr S, b: ptr S, c: ptr S, d: ptr S) -> void {
    var x: S = S { u: [0 as c_uint, ..] };
    var y: S = S { u: [0 as c_uint, ..] };
    var rp: ptr S = r;
    var ap: ptr S = a;
    var bp: ptr S = b;
    var cp: ptr S = c;
    var dp: ptr S = d;
    bar((&x) as ptr S, ap, 1);
    foo((&y) as ptr S, cp, 1);
    unsafe {
        (*rp).u[0] = (*ap).u[0] ^ x.u[0] ^ (((*bp).u[0] >> 11) & ((((0xdfff as u32) << 16) | (0xffef as u32)) as c_uint)) ^ y.u[0] ^ ((*dp).u[0] << 18);
        (*rp).u[1] = (*ap).u[1] ^ x.u[1] ^ (((*bp).u[1] >> 11) & ((((0xddfe as u32) << 16) | (0xcb7f as u32)) as c_uint)) ^ y.u[1] ^ ((*dp).u[1] << 18);
        (*rp).u[2] = (*ap).u[2] ^ x.u[2] ^ (((*bp).u[2] >> 11) & ((((0xbffa as u32) << 16) | (0xffff as u32)) as c_uint)) ^ y.u[2] ^ ((*dp).u[2] << 18);
        (*rp).u[3] = (*ap).u[3] ^ x.u[3] ^ (((*bp).u[3] >> 11) & ((((0xbfff as u32) << 16) | (0xfff6 as u32)) as c_uint)) ^ y.u[3] ^ ((*dp).u[3] << 18);
    }
}
fn main() -> i32 {
    var a: [6]S = [
        S { u: [(((0x0000 as u32) << 16) | (0x04d3 as u32)) as c_uint, (((0xbc54 as u32) << 16) | (0x48db as u32)) as c_uint, (((0xf22b as u32) << 16) | (0xde9f as u32)) as c_uint, (((0xebb4 as u32) << 16) | (0x4f8f as u32)) as c_uint] },
        S { u: [(((0x03a3 as u32) << 16) | (0x2799 as u32)) as c_uint, (((0x60be as u32) << 16) | (0x8246 as u32)) as c_uint, (((0xa2d2 as u32) << 16) | (0x66ed as u32)) as c_uint, (((0x7aa1 as u32) << 16) | (0x8536 as u32)) as c_uint] },
        S { u: [(((0x15a3 as u32) << 16) | (0x8518 as u32)) as c_uint, (((0xcf65 as u32) << 16) | (0x5ce1 as u32)) as c_uint, (((0xf3e0 as u32) << 16) | (0x9994 as u32)) as c_uint, (((0x50ef as u32) << 16) | (0x69fe as u32)) as c_uint] },
        S { u: [(((0x8827 as u32) << 16) | (0x4b07 as u32)) as c_uint, (((0xe7c9 as u32) << 16) | (0x4866 as u32)) as c_uint, (((0xc0ea as u32) << 16) | (0x9f47 as u32)) as c_uint, (((0xb6a8 as u32) << 16) | (0x3c43 as u32)) as c_uint] },
        S { u: [(((0xcd0d as u32) << 16) | (0x0032 as u32)) as c_uint, (((0x5d47 as u32) << 16) | (0xf5d7 as u32)) as c_uint, (((0x5a0a as u32) << 16) | (0xfbf6 as u32)) as c_uint, (((0xaea8 as u32) << 16) | (0x7b24 as u32)) as c_uint] },
        S { u: [(((0x0000 as u32) << 16) | (0x0000 as u32)) as c_uint, (((0x0000 as u32) << 16) | (0x0000 as u32)) as c_uint, (((0x0000 as u32) << 16) | (0x0000 as u32)) as c_uint, (((0x0000 as u32) << 16) | (0x0000 as u32)) as c_uint] }];
    baz((&a[5]) as ptr S, (&a[0]) as ptr S, (&a[1]) as ptr S, (&a[2]) as ptr S, (&a[3]) as ptr S);
    if (a[4].u[0] != a[5].u[0] || a[4].u[1] != a[5].u[1]
        || a[4].u[2] != a[5].u[2] || a[4].u[3] != a[5].u[3]) {
        abort();
    }
    return 0;
}
