// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22098-1.c
// tags: portable c89 needs-libc
// c-note: the compound literal &(int []){0, 1, 2}[++a] becomes a local
// c-note: [3]i32 array; ++a is sequenced before the indexing. The
// c-note: uintptr_t cast and the cast back to int* for dereference are
// c-note: inside unsafe (uintptr_t is usize). Dereference reads go
// c-note: through locals.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: i32 = 0;
    var arr: [3]i32 = [0, 1, 2];
    a += 1;
    var p: ptr i32 = (&arr[a as usize]) as ptr i32;
    var b: usize = 0;
    unsafe { b = p as usize; }
    var pv: i32 = 0;
    var bv2: i32 = 0;
    unsafe {
        pv = *p;
        bv2 = *(b as ptr i32);
    }
    if (a != 1) { abort(); }
    if (pv != 1) { abort(); }
    if (bv2 != 1) { abort(); }
    exit(0);
    return 0;
}
