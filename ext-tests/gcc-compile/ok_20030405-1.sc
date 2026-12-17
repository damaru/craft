// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030405-1.c
// tags: portable c89
// c-note: __SIZE_TYPE__ size_t becomes usize; the file-scope str
// c-note: (a str type name) is renamed str_v; char *x is zero-
// c-note: initialised to null; dereferences are sequenced through
// c-note: the unsafe block.
const str_v: str = "mingo";
extern "C" {
    fn strlength(s: ptr const c_char) -> usize;
    fn foo() -> c_char;
}
fn bar() -> i32 {
    var c: usize = strlength(str_v);
    var x: ptr c_char = null;
    while (c < 10) {
        if (c > 5) {
            unsafe {
                *x = foo();
            }
        }
        var xc: c_char = 0;
        unsafe {
            xc = *x;
        }
        if (xc < ('a' as c_char)) {
            break;
        }
    }
    var eq3: bool = false;
    unsafe {
        eq3 = (*x == ('3' as c_char));
    }
    return eq3 as i32;
}
