// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930513-2.c
// tags: portable c89 needs-libc
// c-note: sub3's const int * parameter becomes ptr const i32; the static
// c-note: local i in eq becomes the file-scope var eq_i read and written
// c-note: inside unsafe; K&R parameters are normalized to typed params.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var eq_i: i32 = 0;
fn sub3(ip: ptr const i32) -> void {
}
fn eq(a: i32, b: i32) -> void {
    unsafe {
        if (a != eq_i) {
            abort();
        }
        eq_i += 1;
    }
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 4; i += 1) {
        const j: i32 = i;
        var k: i32 = 0;
        unsafe {
            sub3((&j) as ptr const i32);
        }
        k = j;
        eq(k, k);
    }
    exit(0);
    return 0;
}
