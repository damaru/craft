// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921204-1.c
// tags: portable c89 needs-cpp needs-libc
// c-note: #if __INT_MAX__ < 2147483647 takes the else branch (LP64).
// c-note: The bit-field union is rewritten as a plain c_uint word:
// c-note: b0 is bit 0, b18 is bit 18 (262144) and b20 is bit 20
// c-note: (1048576), set/cleared with masks. a.b.b0 = 0 was clearing
// c-note: bit 0, already clear in 0x4000000 (via a u32 local).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct bu_s { w: c_uint }
fn f(i: bu_s) -> bu_s {
    var o: bu_s = i;
    var m18u: u32 = 262144;
    var m18: c_uint = m18u as c_uint;
    var m20u: u32 = 1048576;
    var m20: c_uint = m20u as c_uint;
    var both: c_uint = m18 | m20;
    var b0: c_uint = o.w & 1;
    if ((b0 as i32) != 0) {
        o.w = o.w | both;
    } else {
        var mx: c_uint = 0 - 1;
        var nmask: c_uint = mx ^ both;
        o.w = o.w & nmask;
    }
    return o;
}
fn main() -> i32 {
    var wv: u32 = 67108864;
    var a: bu_s = bu_s { w: wv as c_uint };
    var r: bu_s = f(a);
    if (a.w != r.w) { abort(); }
    exit(0);
    return 0;
}
