// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960405-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: long double maps to f64 and the X macro becomes a plain
// c-note: fn, so the huge literal is a runtime value rather than an
// c-note: item-level float const. The #if resolves to the taken
// c-note: branch (neither __vax__ nor _CRAY is defined).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bigx() -> f64 {
    return 5.9486574767861588254287966331400356538172e4931;
}
fn main() -> i32 {
    var x: f64 = bigx() + bigx();
    var y: f64 = 2.0 * bigx();
    if (x != y) {
        abort();
    }
    exit(0);
    return 0;
}
