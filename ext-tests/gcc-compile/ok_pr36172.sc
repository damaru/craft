// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36172.c
// tags: portable c89
// c-note: __SIZE_TYPE__ becomes usize. The for condition *fcs is read
// c-note: through a temp at the top of a while(true) loop; the (float *)
// c-note: and (__SIZE_TYPE__) fcs casts are inside unsafe.
extern "C" {
    fn f(p: ptr f32) -> i32;
}
fn FcCharSetFreeze(fcs: ptr i32, b: i32) -> usize {
    var a: i32 = 0;
    var i: i32 = 0;
    while (true) {
        var lim: i32 = 0;
        unsafe {
            lim = *fcs;
        }
        if ((i < lim) == false) { break; }
        var leaf: ptr f32 = null;
        unsafe {
            leaf = fcs as ptr f32;
        }
        var hash: i32 = f(leaf);
        if (hash != 0) { a = b; }
        if (a == 0) { return 0; }
        i += 1;
    }
    var res: usize = 0;
    unsafe {
        res = fcs as usize;
    }
    return res;
}
