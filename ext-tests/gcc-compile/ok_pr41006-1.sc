// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41006-1.c
// tags: portable c89
// c-note: the parameter named fn is reserved and renamed fnp. The K&R
// c-note: () function type becomes () -> i32. Casts of the function
// c-note: pointer variable and of &acceptex_fn are sequenced inside
// c-note: unsafe; xWSAIoctl is a declaration-only extern "C" fn.
type FARPROC = () -> i32;
type LPFN_ACCEPTEX = (ptr void) -> i32;
var acceptex_fn: LPFN_ACCEPTEX = null;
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
