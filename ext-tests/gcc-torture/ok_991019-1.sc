// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991019-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous-struct typedef material_type becomes a named
// c-note: struct; main's material_type variable x is mv.
struct material_type { epsilon: f64 }
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(x: f64) -> material_type {
    var m: material_type = material_type { epsilon: 1.0 + x };
    return m;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        var mv: material_type = foo(1.0);
        if (mv.epsilon != 1.0 + 1.0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
