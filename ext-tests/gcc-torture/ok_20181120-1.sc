// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20181120-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 15-bit bit-field f1 is rewritten as a mask of f0
// c-note: (f1 reads are (f0 & 0x7fff)); the union becomes a struct with
// c-note: only f0 because f0/f1 aliasing is replaced by the mask; volatile
// c-note: dropped; 0x4030201 is built from 16-bit chunks in a c_uint const;
// c-note: the var globals e/u/d and *e are accessed in unsafe.
const UV: c_uint = ((0x0403 as c_uint) << (16 as c_uint)) | (0x0201 as c_uint);
extern "C" {
    fn abort() -> void;
}
struct U1 { f0: c_uint }
var d: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var e: ptr i32 = null;
const u: U1 = U1 { f0: UV };
fn main() -> i32 {
    unsafe {
        e = (&d) as ptr i32;
        for (c = 0; c <= 1; c = c + 1) {
            var f: U1 = U1 { f0: UV };
            if (c == 1) {
                var bv: i32 = b;
            }
            *e = (f.f0 & (0x7fff as c_uint)) as i32;
        }
        if (d != ((u.f0 & (0x7fff as c_uint)) as i32)) {
            abort();
        }
    }
    return 0;
}
