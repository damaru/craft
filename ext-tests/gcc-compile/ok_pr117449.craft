// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr117449.c
// tags: portable c89
// c-note: 64 - 8 folds to 56 for the c_ulong shift. The three a[i]
// c-note: reads in C become one sequenced read. Var globals in unsafe.
var a: ptr c_ulong = null;
var i: i32 = 0;
fn f() -> void {
    unsafe {
        i = 0;
    }
    while (true) {
        var lv: i32 = 0;
        unsafe {
            lv = i;
        }
        if (!(lv < 80)) {
            break;
        }
        unsafe {
            var ap: ptr c_ulong = a;
            var idx: usize = lv as usize;
            var v: c_ulong = ap[idx];
            ap[idx] = (((v >> (8 as c_ulong)) | (v << (56 as c_ulong))) ^ v);
            i += 1;
        }
    }
}
