// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000605-2.c
// tags: portable c89 needs-libc
// c-note: struct F keeps its tag; the redundant (const struct F*) cast on
// c-note: x is dropped; the for loop becomes while with (*x).i += 1 at the
// c-note: bottom; ++timeout is sequenced as timeout += 1 then the test;
// c-note: all pointer field accesses are inside unsafe.
struct F { i: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1(x: ptr F, y: ptr F) -> void {
    unsafe {
        var timeout: i32 = 0;
        while ((*x).i < (*y).i) {
            timeout += 1;
            if (timeout > 5) {
                abort();
            }
            (*x).i += 1;
        }
    }
}
fn main() -> i32 {
    var x: F = F { i: 0 };
    var y: F = F { i: 1 };
    x.i = 0;
    y.i = 1;
    f1((&x) as ptr F, (&y) as ptr F);
    exit(0);
    return 0;
}
