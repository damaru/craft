// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030501-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC nested function retframe_block, which captures size, is
// c-note: rewritten inline as size + 5; main keeps its argc/argv params.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var size: i32 = 10;
    if (size + 5 != 15) {
        abort();
    }
    exit(0);
    return 0;
}
