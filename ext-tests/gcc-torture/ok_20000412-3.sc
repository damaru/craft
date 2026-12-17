// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000412-3.c
// tags: portable c89 needs-libc
// c-note: f is defined before z because C relies on an implicit declaration
// c-note: for the forward call; xxx is zero-initialized instead of left
// c-note: uninitialized; char stores use as c_char and the char sum is
// c-note: widened with as i32.
struct X { y: c_char, x: [32]c_char }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: X, y: X) -> i32 {
    if (x.y != y.y) {
        return 'F' as i32;
    }
    return (x.x[0] as i32) + (y.x[0] as i32);
}
fn z() -> i32 {
    var xxx: X = X { y: 0, x: [0, ..] };
    xxx.x[0] = '0' as c_char;
    xxx.x[31] = '0' as c_char;
    xxx.y = 0xf as c_char;
    return f(xxx, xxx);
}
fn main() -> i32 {
    var val: i32 = z();
    if (val != 0x60) {
        abort();
    }
    exit(0);
    return 0;
}
