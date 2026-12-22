// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40404.c
// tags: portable c99 needs-libc needs-cpp
// c-note: #if resolved for sizeof(int) > 2 (unsigned int field);
// c-note: the 17-bit bit-field becomes a plain c_uint field (the
// c-note: stored value 0x1ffff fits, so truncation is not
// c-note: observable). Large constants are composed through u32
// c-note: locals (E313); global access is in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S_s {
    ui17: c_uint
}
var s_g: S_s = S_s { ui17: 0 };
fn main() -> i32 {
    const v1: u32 = 0x1ffff;
    const v2: u32 = 0xfffffffe;
    unsafe {
        s_g.ui17 = v1 as c_uint;
        if (s_g.ui17 >= (v2 as c_uint)) {
            abort();
        }
    }
    return 0;
}
