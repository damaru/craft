// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/floatunsisf-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if __INT_MAX__ >= 0x7fffffff resolves to the c_uint branch; volatile is
// c-note: dropped. 0x80000081 exceeds the i32 literal range (E313), so it is built
// c-note: from 16-bit chunks. The file-scope u/f1/f2 become locals in main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var uv: u32 = ((32768 as u32) * (65536 as u32)) + (129 as u32);
    var u: c_uint = uv as c_uint;
    var f1: f32 = u as f32;
    var f2: f32 = u as f32;
    if (f1 != f2) {
        abort();
    }
    exit(0);
    return 0;
}
