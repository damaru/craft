// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000511-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: dg option -std=gnu89 dropped. Definitions are reordered (f
// c-note: before z, which calls it) since SafeC has no forward
// c-note: declarations. The chained assignment xxx.x[0] = xxx.x[31] = '0'
// c-note: is sequenced. typedef X becomes a named struct X.
struct X {
    y: c_char,
    x: [32]c_char
}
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
    xxx.x[31] = '0' as c_char;
    xxx.x[0] = xxx.x[31];
    xxx.y = 15 as c_char;
    return f(xxx, xxx);
}
fn main() -> i32 {
    var val: i32 = z();
    if (val != 96) {
        abort();
    }
    exit(0);
    return 0;
}
