// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68648.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) dropped; constants above i32
// c-note: range are built in u64 locals and converted (literal
// c-note: range checks would otherwise reject them); main gains
// c-note: the missing return 0.
extern "C" {
    fn abort() -> void;
}
fn foo() -> i32 {
    return 123;
}
fn bar() -> i32 {
    var c1: i32 = 1;
    var big1: u64 = 4294967295;
    var big2: u64 = 4073709551608;
    var tmp: u64 = big1 ^ (((foo() as u64)) | big2);
    c1 = c1 | (tmp as i32);
    return c1;
}
fn main() -> i32 {
    var exp64: u64 = 0x83fd4005;
    var expu: c_uint = exp64 as c_uint;
    if (((bar() as c_uint)) != expu) {
        abort();
    }
    return 0;
}
