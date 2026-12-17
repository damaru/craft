// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921208-2.c
// tags: portable c89 needs-libc
// c-note: K&R g() normalized to (f64, f64) since both calls pass two
// c-note: doubles; f() implicit int return becomes void since the value
// c-note: is never used. The dg-require stack-size/untyped-assembly
// c-note: harness directives have no SafeC equivalent and are dropped;
// c-note: the int i is converted to f64 in the 1.0 + i / 2.0 * 3.0 terms.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn g(a: f64, b: f64) -> void {
}
fn f() -> void {
    var a: [100000]f32 = [0.0, ..];
    for (var i: i32 = 0; i < 1; i += 1) {
        g(1.0, 1.0 + (i as f64) / 2.0 * 3.0);
        g(2.0, 1.0 + (i as f64) / 2.0 * 3.0);
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
