// expect: E003 line 13
// expect: E003 line 17
// expect: E003 line 22
// q: Q83
// §9.1: a parameter is immutable unless it is marked `var`, so mutating a
// field of a by-value parameter is illegal.  The diagnostic names the
// parameter the write goes through, not the field declaration it resolves
// to (ISS-191 row 3): the subject of the error is the immutable binding.
struct S { x: i32 }
struct T { s: S }

fn param(s: S) -> void {
    s.x = 1;
}

fn nested(t: T) -> void {
    t.s.x = 2;
}

fn local_const() -> void {
    const c: S = S { x: 0 };
    c.x = 3;
}
