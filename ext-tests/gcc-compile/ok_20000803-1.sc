// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000803-1.c
// tags: portable c89
// c-note: static is dropped. The loop bound gl_cnt is read into st
// c-note: inside unsafe before the for loop; the body stores through
// c-note: the var globals inside unsafe.
var gl_cnt: i32 = 0;
var gl_buf: [1024]c_char = [0, ..];
fn gl_yank() -> void {
    var st: i32 = 0;
    unsafe {
        st = gl_cnt;
    }
    for (var i: i32 = st; i >= 0; i -= 1) {
        unsafe {
            gl_buf[(i + 10) as usize] = gl_buf[i as usize];
        }
    }
}
