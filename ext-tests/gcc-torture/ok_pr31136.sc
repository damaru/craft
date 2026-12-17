// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr31136.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 4-bit and 6-bit fields become plain c_uint fields;
// c-note: assignments mask with 15/63 to reproduce the C truncation
// c-note: (31 -> b4 15 -> b6 15). The var global struct is accessed
// c-note: in main inside an unsafe block.
extern "C" {
    fn abort() -> void;
}
struct sb_t { b4: c_uint, b6: c_uint }
var sb: sb_t = sb_t { b4: 0, b6: 0 };
fn main() -> i32 {
    unsafe {
        sb.b6 = (31 as c_uint) & (63 as c_uint);
        sb.b4 = sb.b6 & (15 as c_uint);
        sb.b6 = sb.b4 & (63 as c_uint);
        if (sb.b6 != (15 as c_uint)) {
            abort();
        }
    }
    return 0;
}
