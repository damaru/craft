// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120207-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline dropped. fn test renamed test_fn (test is reserved). strcpy is
// c-note: declared in an extern block (not spelled qualified via cinclude); the
// c-note: source literal is the named str const digits via raw_ptr. Pointer
// c-note: forward/backward adjustment and output[0] are in unsafe.
const digits: str = "0123456789";
extern "C" {
    fn abort() -> void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
}
fn test_fn(a: i32) -> c_char {
    var buf: [16]c_char = [0 as c_char, ..];
    var output: ptr c_char = null;
    unsafe {
        strcpy((&buf[0]) as ptr c_char, raw_ptr(digits) as ptr const c_char);
        output = (&buf[0]) as ptr c_char;
        output = output + (a as usize);
        output = output - 1;
        return output[0];
    }
}
fn main() -> i32 {
    if ((test_fn(2) as i32) != ('1' as i32)) {
        abort();
    }
    return 0;
}
