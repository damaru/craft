// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22098-3.c
// tags: portable c89 needs-libc
// c-note: the compound literal &(int []){0, f(), 2}[1] becomes a local
// c-note: [3]i32 array whose element 1 is assigned from an explicit f()
// c-note: call, so the construction side effect on n is preserved. The
// c-note: uintptr_t cast and back are inside unsafe (uintptr_t is usize).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var n: i32 = 0;
fn f() -> i32 {
    var nv: i32 = 0;
    unsafe {
        n += 1;
        nv = n;
    }
    return nv;
}
fn main() -> i32 {
    var arr: [3]i32 = [0, 1, 2];
    arr[1] = f();
    var p: ptr i32 = (&arr[1]) as ptr i32;
    var b: usize = 0;
    unsafe { b = p as usize; }
    var pv: i32 = 0;
    var bv2: i32 = 0;
    var nv: i32 = 0;
    unsafe {
        pv = *p;
        bv2 = *(b as ptr i32);
        nv = n;
    }
    if (pv != 1) { abort(); }
    if (bv2 != 1) { abort(); }
    if (nv != 1) { abort(); }
    exit(0);
    return 0;
}
