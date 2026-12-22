// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22098-2.c
// tags: portable c89 needs-libc
// c-note: the compound literal &(int []){0, 1, 2}[1] becomes a local
// c-note: [3]i32 array. The uintptr_t cast and the cast back to int* for
// c-note: dereference are inside unsafe (uintptr_t is usize).
// c-note: Dereference reads go through locals.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var arr: [3]i32 = [0, 1, 2];
    var p: ptr i32 = (&arr[1]) as ptr i32;
    var b: usize = 0;
    unsafe { b = p as usize; }
    var pv: i32 = 0;
    var bv2: i32 = 0;
    unsafe {
        pv = *p;
        bv2 = *(b as ptr i32);
    }
    if (pv != 1) { abort(); }
    if (bv2 != 1) { abort(); }
    exit(0);
    return 0;
}
