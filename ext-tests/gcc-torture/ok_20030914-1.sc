// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030914-1.c
// tags: portable c89 needs-libc
// c-note: long double maps to f64 (no SafeC long double spelling); pc is a
// c-note: var parameter because the C code assigns to it (pc += ...).
struct s { val: [16]i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(pa: i32, pb: s, var pc: f64) -> f64 {
    for (var i: i32 = 0; i < 16; i += 1) {
        pc += pb.val[i] as f64;
    }
    return pc;
}
fn main() -> i32 {
    var x: s = s { val: [0, ..] };
    for (var i: i32 = 0; i < 16; i += 1) {
        x.val[i] = i + 1;
    }
    if (f(1, x, 10000.0) != 10136.0) {
        abort();
    }
    exit(0);
    return 0;
}
