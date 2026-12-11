// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19930510-1.c
// tags: portable needs-libc
// c-note: the C file is mostly an invalid preprocessor directive test: the
// "#ugly "foobar" 3" line exercises a cpp diagnostic ("invalid directive")
// and has no SafeC counterpart; the #define ugly 3 is unused. The translatable
// part is main, which exits with status 0. exit is declared locally as in the
// C source's "extern void exit (int);" (c99 spelling: c_int parameter); the
// literal 0 takes c_int from context, so no cast is needed.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    exit(0);
    return 0;
}