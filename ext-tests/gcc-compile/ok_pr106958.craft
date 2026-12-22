// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr106958.c
// tags: portable c89
// c-note: the void bar(int) prototype becomes an extern "C"
// c-note: declaration; pointer-null tests compare against null.
extern "C" {
    fn bar(v: c_int) -> void;
}
var a: i32 = 0;
fn foo(x: ptr c_char, y: ptr c_char) -> void {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    var b: i32 = 0;
    if (av != 0) {
        b = 1;
    } else {
        b = 0;
    }
    var c: i32 = 0;
    if (x != null) {
        c = 1;
    } else {
        c = 0;
    }
    var d: i32 = 0;
    if (y != null) {
        d = 1;
    } else {
        d = 0;
    }
    var arg: c_int = (b | c | d) as c_int;
    bar(arg);
}
