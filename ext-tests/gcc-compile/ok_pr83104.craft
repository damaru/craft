// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83104.c
// tags: portable c89
// c-note: pointer subtraction a - (int *)0 is spelled with usize casts
// c-note: inside unsafe (pointer subtraction is undefined); a return is
// c-note: added for the fall-through path C leaves undefined.
var a: ptr i32 = null;
fn foo() -> i32 {
    var av: ptr i32 = null;
    unsafe {
        av = a;
    }
    if (av != null) {
        unsafe {
            var diff: usize = (av as usize) - (0 as usize);
            if (diff > (0 as usize)) {
                return 0;
            }
        }
    }
    return 1;
}
