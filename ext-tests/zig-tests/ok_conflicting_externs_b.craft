// source: refs/zig/test/behavior/conflicting_externs/b.zig
// tags: portable zig
// c-note: exported definition conflicting with extern declaration in a.zig modelled as plain fn taking ptr; optional pointer as ptr, struct with c_int field kept
struct A {
    field: c_int,
}

fn issue529(a: ptr A) -> void {
    var p: ptr A = a;
    if (p == null) {
        return;
    }
    return;
}

fn main() -> i32 {
    var a: A = A { field: 0 };
    var p: ptr A = (&a) as ptr A;
    issue529(p);
    return 0;
}
