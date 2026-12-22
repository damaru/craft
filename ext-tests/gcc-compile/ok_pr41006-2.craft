// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41006-2.c
// tags: portable c89 gcc-ext
// c-note: the parameter named fn is reserved and renamed fnp.
// c-note: __restrict__ is dropped. &func and &acceptex_fn casts are
// c-note: sequenced inside unsafe; xWSAIoctl is declaration-only.
type FARPROC = ptr i32;
var acceptex_fn: FARPROC = null;
extern "C" {
    fn xWSAIoctl(p: ptr void) -> i32;
}
fn get_fn(fnp: ptr FARPROC) -> void {
    var func: FARPROC = null;
    var pv: ptr void = null;
    unsafe {
        pv = (&func) as ptr void;
    }
    if (xWSAIoctl(pv) == 0) {
        unsafe {
            *fnp = func;
        }
    }
}
fn get_fn_pointers() -> void {
    var pp: ptr FARPROC = null;
    unsafe {
        pp = (&acceptex_fn) as ptr FARPROC;
    }
    get_fn(pp);
}
