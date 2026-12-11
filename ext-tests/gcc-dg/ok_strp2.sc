// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/strp2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (C99 6.10.3.3 corner case): hash_hash/mkstr/
// c-note: in_between/join paste x ## y through rescanning, so
// c-note: p[] = join(x,y) equals q[] = "x ## y"; main aborts unless
// c-note: strcmp(p,q)==0. SafeC has no preprocessor or ## pasting,
// c-note: so the macros are hand-resolved: p and q are item-level
// c-note: const str values both holding "x ## y", strcmp/abort keep
// c-note: C shapes as extern "C" fns with str passed as
// c-note: raw_ptr(s) as ptr const c_char.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const p: str = "x ## y";
const q: str = "x ## y";
fn main() -> i32 {
    if (strcmp(raw_ptr(p) as ptr const c_char, raw_ptr(q) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
