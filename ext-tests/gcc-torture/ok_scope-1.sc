// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/scope-1.c
// tags: portable c89 needs-libc
// c-note: the file-scope v is renamed vg because the inner block's
// c-note: extern int v declaration (which names the file-scope object,
// c-note: not the shadowing local v = 4) has no same-name spelling in
// c-note: SafeC; the global is read inside unsafe (E401).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var vg: i32 = 3;
fn f() -> void {
    var v: i32 = 4;
    var gv: i32 = 0;
    unsafe {
        gv = vg;
    }
    if (gv != 3) {
        abort();
    }
    if (v != 4) {
        abort();
    }
}
fn main() -> i32 {
    f();
    exit(0 as c_int);
    return 0;
}
