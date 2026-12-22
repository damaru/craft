// source: refs/zig/test/behavior/multiple_externs_with_conflicting_types.zig
// tags: portable zig needs-libc
// c-note: extern fn issue529 declared twice with structurally identical extern struct A (local decl and conflicting_externs/a.zig) and defined in conflicting_externs/b.zig; modelled as one hand extern over a named struct, called with null via a var (bare null aborts checker) and with a local value
struct A {
    field: c_int,
}

extern "C" {
    fn issue529(a: ptr A) -> void;
}

fn main() -> i32 {
    var none: ptr A = null;
    issue529(none);
    var v: A = A { field: 0 };
    var p: ptr A = (&v) as ptr A;
    issue529(p);
    return 0;
}
