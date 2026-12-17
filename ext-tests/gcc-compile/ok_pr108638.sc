// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr108638.c
// tags: portable c89 needs-cpp
// c-note: __SIZEOF_LONG_LONG__ * __CHAR_BIT__ resolves to 8 * 8 =
// c-note: 64 by hand. The for over the global a is a while loop
// c-note: that reloads a in unsafe and stores av + 1 at the end.
var a: c_longlong = 0;
var b: i32 = 0;
fn foo() -> void {
    unsafe {
        a = (0 as c_longlong);
    }
    while (true) {
        var av: c_longlong = 0;
        unsafe {
            av = a;
        }
        if (!(av < (64 as c_longlong))) {
            break;
        }
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        if (bv != 0) {
            var sh: c_longlong = av << av;
            unsafe {
                b = bv | (sh as i32);
            }
        }
        unsafe {
            a = av + (1 as c_longlong);
        }
    }
}
