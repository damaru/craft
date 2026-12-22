// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991030-1.c
// tags: portable c99 needs-libc
// c-note: the hex float literal 0x1.fp1 is spelled as its decimal value
// c-note: 3.875; the file-scope float global becomes a local (an item
// c-note: level float const fails E603).
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: f64 = 3.875;
    if (x != 3.875) {
        abort();
    }
    exit(0);
    return 0;
}
