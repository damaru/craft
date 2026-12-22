// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921203-1.c
// tags: portable c89 needs-libc
// c-note: char dispstr[] is given the size the literal needs (11
// c-note: chars plus NUL). strcpy comes from cinclude string.h;
// c-note: taking the address of the global array is inside unsafe.
use strh = cinclude("string.h");
var dispstr: [12]c_char = [0, ..];
fn f() -> i32 {
    var dp: ptr c_char = null;
    unsafe {
        dp = (&dispstr[0 as usize]) as ptr c_char;
    }
    strh.strcpy(dp, "xxxxxxxxxxx");
    return 0;
}
