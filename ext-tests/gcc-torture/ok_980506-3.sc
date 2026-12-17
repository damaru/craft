// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980506-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strlen/__builtin_memset become cinclude string.h
// c-note: strlen/memset; the ++m in the memset call is sequenced before
// c-note: the call; the string literal becomes a c_char array; K&R
// c-note: main parameters are dropped (unused).
use cs = cinclude("string.h");
var lookup_table: [257]c_uchar = [0, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn build_lookup(pattern: ptr const c_char) -> i32 {
    var m: i32 = 0;
    unsafe {
        m = (cs.strlen(pattern) as i32) - 1;
        m += 1;
        cs.memset((&lookup_table[0]) as ptr void, m as c_int, 257 as usize);
    }
    return m;
}
fn main() -> i32 {
    var bind: [5]c_char = ['b' as c_char, 'i' as c_char, 'n' as c_char, 'd' as c_char, 0];
    if (build_lookup((&bind[0]) as ptr const c_char) != 4) {
        abort();
    } else {
        exit(0);
    }
    return 0;
}
