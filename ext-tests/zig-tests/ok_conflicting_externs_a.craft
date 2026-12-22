// source: refs/zig/test/behavior/conflicting_externs/a.zig
// tags: portable zig
// c-note: conflicting extern declaration modelled as hand extern with optional pointer as ptr; struct with c_int field kept
struct A {
    field: c_int,
}

extern "C" {
    fn issue529(a: ptr A) -> void;
}

fn main() -> i32 {
    var a: A = A { field: 0 };
    var p: ptr A = (&a) as ptr A;
    if (p == null) {
        return 1;
    }
    return 0;
}
