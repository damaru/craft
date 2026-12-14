// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3451.c
// tags: c2y c23
// review: fixed reads of the four var struct globals wrapped in unsafe (ISS-173)
// c-note: upstream (C2y, N3451) checks initialisation of anonymous struct/
// union members within the containing object: s = {1, 2}, u = {3},
// t = {{.b = 1}, 2} and the designated form v = {.b = 1, 2}, each pinned by
// a static_assert. SafeC has no anonymous members and no constexpr/static_
// assert, so every anonymous aggregate is given a generated type name and a
// named field and the promoted accesses are rewritten through that name
// (t.b -> t.u.b, v.b -> v.u.b); the four objects become plain `var` items
// (const struct literals do not lower, E601) and the static_asserts become
// value checks in main. The unnamed bit-fields (int : 12, int : 16) have no
// SafeC counterpart and are dropped (plain fields otherwise, widths
// ignored); the inner union's void* member p is dropped because ptr members
// do not lower, and its float member a is kept but never read. The {1, 2}
// and {3} initialisers become fully spelled struct/union literals, and the
// v = {.b = 1, 2} designated-through-anonymous form becomes a nested
// literal for the inner union plus the positional char member. main is
// added for the run-mode area (the C test has none).
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
struct S3451 {
    a: i32,
    b: c_long,
}

union U3451 {
    c: c_char,
}

union T3451U {
    a: f32,
    b: i32,
}

struct T3451 {
    u: T3451U,
    c: c_char,
}

union V3451U {
    a: f32,
    b: i32,
}

struct V3451 {
    u: V3451U,
    c: c_char,
}

var s: S3451 = S3451 { a: 1, b: 2 };

var u: U3451 = U3451 { c: 3 };

var t: T3451 = T3451 { u: T3451U { b: 1 }, c: 2 };

var v: V3451 = V3451 { u: V3451U { b: 1 }, c: 2 };

fn main() -> i32 {
    unsafe {
        if (s.a != 1) { return 1; }
        if ((s.b as i32) != 2) { return 2; }
        if ((u.c as i32) != 3) { return 3; }
        if (t.u.b != 1) { return 4; }
        if ((t.c as i32) != 2) { return 5; }
        if (v.u.b != 1) { return 6; }
        if ((v.c as i32) != 2) { return 7; }
    }
    return 0;
}
