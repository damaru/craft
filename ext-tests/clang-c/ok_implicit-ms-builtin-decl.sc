// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-ms-builtin-decl.c
// tags: sema
// review: ok
// c-note: upstream expects errors for calling the MS intrinsics without a
// declaration (_byteswap_ushort/_byteswap_uint64 in f, __mulh/__umulh in h)
// and a warning for the incompatible _byteswap_ulong redeclaration, then
// declares them and calls them in g/i. SafeC has no implicit declarations
// and no MS intrinsics, so as an ok_ file the undeclared-call shapes in f/h
// are dropped and only the declared shapes are kept: each intrinsic becomes
// a plain stub fn with the declared signature (wide literals are typed
// locals, since `42 as c_ulonglong` is E314). The x86_64 #if branch is
// taken; the i386 branch is the same functions and is dropped. The warn-only
// `_byteswap_ulong(void)` redeclaration has no definition in C and is kept
// as a stub returning 0. main is added (the C test has none) and calls
// g/i which verify the stub arithmetic.
fn _byteswap_ushort(a: c_ushort) -> c_ushort {
    var v: i32 = a as i32;
    var lo: i32 = v & 255;
    var hi: i32 = (v >> 8) & 255;
    var r: i32 = (lo << 8) | hi;
    return r as c_ushort;
}

fn _byteswap_uint64(a: c_ulonglong) -> c_ulonglong {
    var m: c_ulonglong = 255;
    var b0: c_ulonglong = a & m;
    var b1: c_ulonglong = (a >> 8) & m;
    var b2: c_ulonglong = (a >> 16) & m;
    var b3: c_ulonglong = (a >> 24) & m;
    var b4: c_ulonglong = (a >> 32) & m;
    var b5: c_ulonglong = (a >> 40) & m;
    var b6: c_ulonglong = (a >> 48) & m;
    var b7: c_ulonglong = (a >> 56) & m;
    var r: c_ulonglong = b0 << 56;
    r = r | (b1 << 48);
    r = r | (b2 << 40);
    r = r | (b3 << 32);
    r = r | (b4 << 24);
    r = r | (b5 << 16);
    r = r | (b6 << 8);
    r = r | b7;
    return r;
}

fn _byteswap_ulong() -> c_ulong {
    var z: c_ulong = 0;
    return z;
}

fn __mulh(a: c_longlong, b: c_longlong) -> c_longlong {
    var p: i64 = (a as i64) * (b as i64);
    var s32: i64 = 32;
    var hi: i64 = p >> s32;
    return hi as c_longlong;
}

fn __umulh(a: c_ulonglong, b: c_ulonglong) -> c_ulonglong {
    var m: c_ulonglong = 65535;
    var s16: c_ulonglong = 16;
    var s32: c_ulonglong = 32;
    var lo: c_ulonglong = (a & m) * (b & m);
    var mid1: c_ulonglong = ((a & m) * ((b >> s16) & m)) << s16;
    var mid2: c_ulonglong = (((a >> s16) & m) * (b & m)) << s16;
    var hi: c_ulonglong = ((a >> s16) & m) * ((b >> s16) & m);
    var r: c_ulonglong = lo + mid1 + mid2 + (hi << s32);
    return r >> s32;
}

fn f() -> void {
    return;
}

fn g() -> i32 {
    var a: c_ushort = 42;
    var r1: c_ushort = _byteswap_ushort(a);
    var b: c_ulonglong = 42;
    var r2: c_ulonglong = _byteswap_uint64(b);
    var m: c_ulonglong = 255;
    var low: c_ulonglong = r2 & m;
    var hi: c_ulonglong = (r2 >> 56) & m;
    if ((r1 as i32) == 10752) {
        if (hi == b) {
            if (low as i32 == 0) {
                return 0;
            }
        }
    }
    return 1;
}

fn h() -> void {
    return;
}

fn i() -> i32 {
    var a: c_longlong = 21;
    var two: c_longlong = 2;
    var r1: c_longlong = __mulh(a, two);
    var b: c_ulonglong = 21;
    var two2: c_ulonglong = 2;
    var r2: c_ulonglong = __umulh(b, two2);
    if ((r1 as i32) == 0) {
        if ((r2 as i32) == 0) {
            return 0;
        }
    }
    return 1;
}

fn main() -> i32 {
    f();
    var bad: i32 = g();
    h();
    bad += i();
    return bad;
}
