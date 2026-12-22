// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49049.c
// tags: portable c89 gcc-ext
// c-note: __extension__ typedef of unsigned long long is spelled
// c-note: c_ulonglong directly; LL/ULL suffixes are dropped. The
// c-note: global named ptr is renamed ptrv (keyword), j is zero
// c-note: initialised (uninitialised in C), and return 0 is added
// c-note: where C falls off the end of foo. The big expression is
// c-note: sequenced through typed temporaries; *ptr and *arg2
// c-note: accesses are inside unsafe.
var ptrv: ptr i32 = null;
fn sub(a: i32, b: i32) -> i32 {
    return a - b;
}
fn add(a: c_ulonglong, b: c_ulonglong) -> c_ulonglong {
    return a + b;
}
fn foo(arg1: c_ulonglong, arg2: ptr i32) -> i32 {
    var j: i32 = 0;
    for (j = 0; j < 1; j += 1) {
        var pval: i32 = 0;
        unsafe {
            pval = *ptrv;
        }
        var b1: bool = (j != 0) || (((1 as i32) ^ (0x1)) != 0);
        var b1i: i32 = b1 as i32;
        var s1: i32 = sub(b1i, 1);
        var cmpa: bool = arg1 < (1 as c_ulonglong);
        var cmpai: i32 = cmpa as i32;
        var s2: i32 = sub(1, pval & j);
        var cmpb: bool = cmpai <= s2;
        var cmpbi: i32 = cmpb as i32;
        var s3: i32 = sub(s1, cmpbi);
        var bb: bool = (j != 0) && (j != 0);
        var bbi: i32 = bb as i32;
        var gis: i32 = sub(bbi, 1);
        var firstb: bool = (j != 1) || (gis >= 0);
        var firstbi: i32 = firstb as i32;
        var notj: bool = j == 0;
        var notji: c_ulonglong = (notj as i32) as c_ulonglong;
        var gt: bool = notji > arg1;
        var gtv: c_ulonglong = (gt as i32) as c_ulonglong;
        var ad: c_ulonglong = add(gtv, 353 as c_ulonglong);
        var s4: i32 = sub(firstbi, ad as i32);
        var big: i32 = sub(s3, s4);
        unsafe {
            var old: i32 = *arg2;
            *arg2 = old | big;
        }
    }
    return 0;
}
