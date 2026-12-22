// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtin-constant.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: #ifdef __OPTIMIZE__ resolved to its branch being kept (the test is
// c-note: compiled optimized): __builtin_constant_p(size) is 1 because size
// c-note: is initialised from sizeof, so btest(size) yields "1", passed to
// c-note: foo as a c_char array.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr c_char) -> void {
    var q: ptr c_char = p;
    unsafe {
        if (*q == '0' as c_char) {
            abort();
        }
    }
}
fn main() -> i32 {
    var size: i32 = sizeof(i32) as i32;
    var lit: [2]c_char = ['1' as c_char, 0];
    foo((&lit[0]) as ptr c_char);
    foo((&lit[0]) as ptr c_char);
    exit(0);
    return 0;
}
