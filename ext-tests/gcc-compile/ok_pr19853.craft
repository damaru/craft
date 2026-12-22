// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr19853.c
// tags: portable c89 needs-libc gcc-ext
// c-note: The reserved names struct test and fn test are renamed
// c-note: test_s and test_fn. The static const const_test initializer
// c-note: &global_int is formed inside unsafe (var global borrow).
// c-note: __builtin_memset becomes cinclude string.h memset, called
// c-note: with dummy cast as ptr void inside unsafe.
use st = cinclude("string.h");
struct test_s {
    x: ptr i32
}
var global_test: test_s = test_s { x: null };
var global_int: i32 = 0;
var flag: i32 = 0;
fn test_fn(var dummy: ptr c_char) -> void {
    var const_test: test_s = test_s { x: null };
    var local_test: test_s = test_s { x: null };
    unsafe {
        const_test.x = (&global_int) as ptr i32;
    }
    for (var i: i32 = 0; i < 1; i += 1) {
        unsafe {
            dummy[i as usize] = 0;
        }
    }
    var fl: i32 = 0;
    unsafe {
        fl = flag;
    }
    if (fl != 0) {
        unsafe {
            st.memset(dummy as ptr void, 0, 16 as usize);
        }
    }
    local_test = const_test;
    unsafe {
        global_test = local_test;
    }
}
