// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memset-1.c
// tags: portable c89 needs-libc
// c-note: sizeof(long long) resolves to 8 (MAX_OFFSET/MAX_EXTRA 8);
// c-note: long double member maps to f64. The repeated per-length blocks
// c-note: are concretized to loops. Pointer walks become index loops and
// c-note: the memset result comparison uses usize casts inside unsafe.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Um { buf: [96]c_char, align_int: c_longlong, align_fp: f64 }
var um: Um = Um { buf: [0 as c_char, ..] };
fn fill_a() -> void {
    for (var i: i32 = 0; i < 96; i += 1) {
        unsafe {
            um.buf[i] = 'a' as c_char;
        }
    }
}
fn mset(off: i32, len: i32, ch: c_int) -> void {
    var rp: usize = 0 as usize;
    var ep: usize = 0 as usize;
    unsafe {
        var pp: ptr void = cs.memset((&um.buf[off]) as ptr void, ch, len as usize);
        rp = pp as usize;
        ep = ((&um.buf[off]) as ptr c_char) as usize;
    }
    if (rp != ep) {
        abort();
    }
}
fn verify(off: i32, len: i32, expect: c_char) -> void {
    for (var i: i32 = 0; i < off; i += 1) {
        var v1: c_char = 0 as c_char;
        unsafe {
            v1 = um.buf[i];
        }
        if (v1 != ('a' as c_char)) {
            abort();
        }
    }
    for (var j: i32 = 0; j < len; j += 1) {
        var v2: c_char = 0 as c_char;
        unsafe {
            v2 = um.buf[off + j];
        }
        if (v2 != expect) {
            abort();
        }
    }
    for (var k: i32 = 0; k < 8; k += 1) {
        var v3: c_char = 0 as c_char;
        unsafe {
            v3 = um.buf[off + len + k];
        }
        if (v3 != ('a' as c_char)) {
            abort();
        }
    }
}
fn main() -> i32 {
    for (var off: i32 = 0; off < 8; off += 1) {
        for (var len: i32 = 1; len < 80; len += 1) {
            fill_a();
            mset(off, len, 0 as c_int);
            verify(off, len, 0 as c_char);
            mset(off, len, 65 as c_int);
            verify(off, len, 'A' as c_char);
            mset(off, len, 66 as c_int);
            verify(off, len, 'B' as c_char);
        }
    }
    exit(0);
    return 0;
}
