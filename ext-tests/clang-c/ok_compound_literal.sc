// source: refs/rust/src/llvm-project/clang/test/Parser/compound_literal.c
// tags: parser
// review: fixed the raw-pointer read of `s` into a local inside a statement-form `unsafe` block (ISS-173 E400)
// c-note: expected-no-diagnostics upstream. The C compound literals
// `(char []){"whatever"}` and `(char(*)){s}` are written as a `str` and the
// address of `s`; `char *` is `ptr u8` because `str` indexing is u8 (the
// `ptr c_char` form does not unify with `raw_ptr(str)`, E300). The second
// compound literal is a self-assignment of the pointer, so it reads `s` back
// through `&s`; the raw-pointer read needs a statement-form `unsafe` block
// (ISS-173 E400).
fn main() -> i32 {
    var st: str = "whatever";
    var s: ptr u8 = raw_ptr(st);
    var p: ptr ptr u8 = (&s) as ptr ptr u8;
    var v: ptr u8 = null;
    unsafe {
        v = *p;
    }
    s = v;
    return 0;
}
