// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030828-2.c
// tags: portable c89 needs-libc
// c-note: struct field/pointer operations are inside unsafe; locals are
// c-note: zero-initialised as C locals are assigned before use.
struct rtx_def {
    code: i32,
}
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var tmp: [2]i32 = [0, 0];
    var s: rtx_def = rtx_def { code: 0 };
    var r: ptr rtx_def = null;
    var p: ptr i32 = null;
    var q: ptr i32 = null;
    unsafe {
        r = (&s) as ptr rtx_def;
        (*r).code = 39;
        p = (&tmp[0]) as ptr i32;
        q = p + 1;
        *q = 0;
        tmp[1] = 39;
        if (*q != 39) {
            abort();
        }
    }
    exit(0);
    return 0;
}
