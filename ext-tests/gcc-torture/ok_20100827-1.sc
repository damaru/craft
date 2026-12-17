// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20100827-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone dropped. do-while(1) becomes while (true) with the
// c-note: break on the null byte kept. ++p sequencing written explicitly;
// c-note: p == 0 written as p == null. String literal becomes named str const sa
// c-note: passed via raw_ptr; char* parameter copied to a local.
const sa: str = "a";
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr c_char) -> i32 {
    var pp: ptr c_char = p;
    var h: i32 = 0;
    while (true) {
        unsafe {
            if (*pp == 0 as c_char) {
                break;
            }
        }
        h += 1;
        unsafe {
            if (pp == null) {
                abort();
            }
            pp = pp + 1;
        }
    }
    return h;
}
fn main() -> i32 {
    var sp: ptr c_char = null;
    unsafe {
        sp = raw_ptr(sa) as ptr c_char;
    }
    if (foo(sp) != 1) {
        abort();
    }
    return 0;
}
