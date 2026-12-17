// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930411-1.c
// tags: portable c89
// c-note: the goto web is flattened into structured if/else
// c-note: (L7/L8/L9 all set i1 then fall into L3; L4 is the
// c-note: i1 == 0 branch). The dg untyped_assembly requirement is
// c-note: dropped (the file contains no asm). g is given the one
// c-note: i32 parameter its only call site passes, and returns 0.
// c-note: All integer-to-pointer casts, dereferences and the
// c-note: global heap accesses are inside unsafe.
var heap: i32 = 0;
fn g(x: i32) -> i32 {
    return 0;
}
fn f(var i1: i32, var i2: i32) -> i32 {
    unsafe {
        i1 = *((((i1 + 4)) as c_long) as ptr i32);
    }
    if (i1 == 0) {
        i1 = g(i2);
        unsafe {
            i1 = *((((i1 + 4)) as c_long) as ptr i32);
        }
        if (i1 == 0) {
            i1 = 0;
        } else {
            i1 = 1;
        }
    } else {
        i1 = 1;
    }
    var heapv: i32 = 0;
    unsafe {
        heapv = heap;
    }
    i2 = heapv - 8;
    unsafe {
        *(((i2 as c_long)) as ptr i32) = 3;
        *((((i2 + 4)) as c_long) as ptr i32) = i1;
        heap = heap - 8;
    }
    return i2;
}
