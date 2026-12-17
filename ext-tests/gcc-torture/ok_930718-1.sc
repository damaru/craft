// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930718-1.c
// tags: portable c89 needs-libc
// c-note: the 1-bit fields f1/f2 become plain i32 fields (only 0/1 are
// c-note: stored); typedef struct rtx_def *rtx becomes type rtx = ptr
// c-note: RtxDef; pointer field accesses are (*orig).f1 style in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct RtxDef { f1: i32, f2: i32 }
type rtx = ptr RtxDef;
fn f(orig_in: rtx) -> rtx {
    var orig: rtx = orig_in;
    unsafe {
        if ((*orig).f1 != 0 || (*orig).f2 != 0) {
            return orig;
        }
        (*orig).f2 = 1;
        return orig;
    }
}
fn f2() -> void {
    abort();
}
fn main() -> i32 {
    var foo: RtxDef = RtxDef { f1: 0, f2: 0 };
    var bar: rtx = null;
    foo.f1 = 1;
    foo.f2 = 0;
    unsafe {
        bar = f((&foo) as ptr RtxDef);
        if (bar != ((&foo) as ptr RtxDef) || (*bar).f2 != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
