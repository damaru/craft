// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr92891.c
// tags: portable c89 gcc-ext
// c-note: the __attribute__((alloc_size(1))) annotation on foo
// c-note: is dropped (an optimisation hint with no SafeC
// c-note: equivalent); the globals are read inside unsafe.
extern "C" {
    fn foo(n: i32) -> ptr c_char;
}
var a: i32 = 0;
var b: i32 = 0;
fn bar() -> void {
    var e: ptr c_char = foo(2);
    while (true) {
        var av: i32 = 0;
        var bv: i32 = 0;
        unsafe {
            av = a;
            bv = b;
        }
        if (av == 0) {
            break;
        }
        if (bv <= 0) {
            continue;
        }
        unsafe {
            e[bv] = 0 as c_char;
        }
    }
}
