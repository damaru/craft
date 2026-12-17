// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920429-1.c
// tags: portable c89 needs-libc
// c-note: typedef unsigned char t becomes type t = c_uchar; implicit-int
// c-note: f/x/main are normalized; c = *p++ is sequenced (read, then
// c-note: increment) in unsafe with the var globals i/j; (c&2) ? 1 : 0
// c-note: becomes if/else; the "ab" literal becomes a c_uchar array.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
type t = c_uchar;
var i: i32 = 0;
var j: i32 = 0;
fn f(var p: ptr t) -> ptr t {
    var c1: t = 0;
    unsafe {
        c1 = *p;
        p = p + 1;
        if ((c1 & (2 as t)) != 0) {
            i = 1;
        } else {
            i = 0;
        }
        j = ((c1 & (7 as t)) as i32) + 1;
    }
    return p;
}
fn main() -> i32 {
    var sarr: [3]t = ['a' as t, 'b' as t, 0];
    var p0: ptr t = (&sarr[0]) as ptr t;
    var p1: ptr t = null;
    p1 = f(p0);
    unsafe {
        if ((p0 + 1) != p1) {
            abort();
        }
    }
    exit(0);
    return 0;
}
