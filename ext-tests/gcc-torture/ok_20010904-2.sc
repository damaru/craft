// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010904-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #ifdef __pdp11__ resolved to the non-pdp11 branch (alignment 32);
// c-note: __attribute__((aligned(32))) becomes pragma(align(32)); the pointer
// c-note: difference is computed as a difference of ptr-to-usize casts.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
pragma(align(32))
struct X { a: i32, b: i32 }
struct Y { x: X, y: [31]X, c: i32 }
var y: [2]Y = [Y { x: X { a: 0, b: 0 }, y: [X { a: 0, b: 0 }, ..], c: 0 }, ..];

fn main() -> i32 {
    unsafe {
        var d: usize = ((&y[1]) as ptr Y as usize) - ((&y[0]) as ptr Y as usize);
        if (d & (31 as usize)) != 0 {
            abort();
        }
    }
    exit(0);
    return 0;
}
