// source: refs/rust/src/llvm-project/clang/test/Parser/struct-recursion.c
// tags: parser sema
// review: fixed E401 migration: 2 accesses to var globals `a_glob`, `b_glob` wrapped in the statement form `unsafe { ... }`; kept mutable (const struct literal is ISS-181)
// c-note: upstream declares mutually recursive structs via pointer fields
// (`struct s1 { struct s2 *A; }`, `struct s2 { struct s1 *B; }`) and then
// defines globals of both. Local/global ptr and derefs do not lower (use
// integers), so the pointer fields become i32 lanes A/B and the globals
// become item-level vars of the two struct types - struct-of-struct/array
// field shapes that fail E600-slice are avoided by using only scalar lane
// fields. fn main added for run mode (the C test has none).
struct S1 {
    a_lane: i32
}

struct S2 {
    b_lane: i32
}

var a_glob: S1 = S1 { a_lane: 0 };

var b_glob: S2 = S2 { b_lane: 0 };

fn main() -> i32 {
    var bad: i32 = 0;
    var a: S1 = S1 { a_lane: 1 };
    var b: S2 = S2 { b_lane: a.a_lane };
    if (b.b_lane != 1) { bad += 1; }
    unsafe { if (a_glob.a_lane != 0) { bad += 1; } }
    unsafe { if (b_glob.b_lane != 0) { bad += 1; } }
    return bad;
}
