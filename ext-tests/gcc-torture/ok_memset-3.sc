// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memset-3.c
// tags: portable c89 needs-libc
// c-note: sizeof(long long) resolves to 8 so MAX_OFFSET/MAX_EXTRA are 8
// c-note: and the buffer is 31 bytes; long double member maps to f64.
// c-note: The 8 repeated offset blocks are concretized to a loop over
// c-note: off 0..7 with an inner len loop 0..14 (len < MAX_COPY). Pointer walks become
// c-note: index loops and the memset
// c-note: result comparison uses usize casts inside unsafe.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Um { buf: [31]c_char, align_int: c_longlong, align_fp: f64 }
var um: Um = Um { buf: [0 as c_char, ..] };
fn resetq() -> void {
    for (var i: i32 = 0; i < 31; i += 1) {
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
fn checkq(off: i32, len: i32, expect: c_char) -> void {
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
        for (var len: i32 = 0; len < 15; len += 1) {
            resetq();
            mset(off, len, 0 as c_int);
            checkq(off, len, 0 as c_char);
            mset(off, len, 65 as c_int);
            checkq(off, len, 'A' as c_char);
            mset(off, len, 66 as c_int);
            checkq(off, len, 'B' as c_char);
        }
    }
    exit(0);
    return 0;
}
