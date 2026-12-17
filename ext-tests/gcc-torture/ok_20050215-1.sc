// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050215-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the __ELF__ branch is kept for this target: aligned(8)
// c-note: becomes pragma(align(8)); the #ifndef __ELF__ abort branch
// c-note: is dropped. size_t is usize; the pointer-to-integer casts
// c-note: and masking are inside unsafe. The (float *) cast in C has
// c-note: no effect on the masked address value.
extern "C" {
    fn abort() -> void;
}
pragma(align(8))
struct V { c: [8]c_char }
var v: V = V { c: [0 as c_char, ..] };
fn main() -> i32 {
    unsafe {
        var w: ptr V = (&v) as ptr V;
        var addr: usize = w as usize;
        var masked: usize = addr & ((0 as usize) - (3 as usize));
        if ((masked % (8 as usize)) != (0 as usize) || ((addr & (1 as usize)) != (0 as usize))) {
            abort();
        }
    }
    return 0;
}
