// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr116348.c
// tags: portable c89
// c-note: Var globals are read and written inside unsafe. The mutable
// c-note: parameter f is a var parameter; for(; f; f++) is sequenced.
var a: ptr i32 = null;
var b: i32 = 0;
var c: c_longlong = 0;
var d: c_longlong = 0;
fn e(var fp: i32) -> void {
    while (true) {
        if (fp == 0) {
            break;
        }
        unsafe {
            var av: ptr i32 = a;
            var idx: usize = fp as usize;
            d += ((av[idx] as c_longlong) * (b as c_longlong));
            c += ((av[idx] as c_longlong) * (3 as c_longlong));
        }
        fp += 1;
    }
}
