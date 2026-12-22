// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961223-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: The inline keyword is dropped (plain fn). The parameter
// c-note: of sub is renamed val because a parameter named s would
// c-note: collide with struct s; it is copied to a local before the
// c-note: field is incremented.
struct s { d: f64 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn sub(val: s) -> s {
    var r: s = val;
    r.d += 1.0;
    return r;
}
fn main() -> i32 {
    var t: s = s { d: 2.0 };
    t = sub(t);
    if (t.d != 3.0) {
        abort();
    }
    exit(0);
    return 0;
}
