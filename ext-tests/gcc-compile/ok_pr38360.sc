// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38360.c
// tags: portable c89 needs-libc gcc-ext
// c-note: no header is included in C, so fputs/fputs_unlocked are
// c-note: implicitly declared and called with one argument. fputs
// c-note: is concretised with a null FILE* second argument;
// c-note: fputs_unlocked keeps a one-argument extern declaration.
// c-note: The -fpermissive dg option changes no code here.
use io = cinclude("stdio.h");
extern "C" {
    fn fputs_unlocked(s: ptr const c_char) -> i32;
}
fn main() -> i32 {
    var fp: ptr io.FILE = null;
    io.fputs("", fp);
    fputs_unlocked("");
    return 0;
}
