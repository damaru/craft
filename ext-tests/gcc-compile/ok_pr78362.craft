// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78362.c
// tags: portable c89
// c-note: long is c_long. The for loop step a-- is sequenced at the
// c-note: end of the while body. The global a is accessed inside
// c-note: unsafe, with (int)a spelled as an as cast.
var a: c_long = 0 as c_long;
fn foo() -> void {
    unsafe {
        while (true) {
            if ((a as i32) != 0) {
                break;
            }
            a = ((a - (1 as c_long)) as c_long);
        }
    }
}
