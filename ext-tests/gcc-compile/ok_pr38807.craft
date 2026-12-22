// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38807.c
// tags: portable c89
// c-note: globals a and b are file-scope vars; reads are sequenced
// c-note: through locals inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
fn baz(x: c_short) -> i32 {
    return x as i32;
}
fn bar(x: i32) -> i32 {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    var t1: i32 = av ^ x ^ av;
    if (baz(t1 as c_short) != 0) {
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        return bv;
    }
    return 0;
}
fn foo() -> i32 {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    var c1: bool = (av == 0) || (1 == (1 - av));
    var arg1: i32 = if (c1) { 1 } else { 0 };
    var c2: bool = (1 != 0) && (av != 0);
    var arg2: i32 = if (c2) { 1 } else { 0 };
    var r1: i32 = bar(arg1);
    if (r1 != 0) {
        return 1;
    }
    return bar(arg2);
}
