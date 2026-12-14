// source: refs/rust/src/llvm-project/clang/test/Sema/warn-gnu-designators.c
// tags: sema
// review: fixed E401 migration: value read under the statement form unsafe { ... }
// c-note: upstream is -verify with expected-no-diagnostics for GNU designators
// `x:17` and range designator `.z[3 ... 5] = 7`. SafeC has only C-style
// designated initialisers, so `x:17` is `x: 17` and the range fills lanes
// 3, 4, 5 with 7. The struct value stays a `var` global (a const struct
// literal is E601, ISS-181) and main reads its fields inside a
// statement-form `unsafe` block (ISS-173). main is added for the
// run-mode area.
struct S {
    x: i32,
    y: i32,
    z0: i32,
    z1: i32,
    z2: i32,
    z3: i32,
    z4: i32,
    z5: i32,
    z6: i32,
    z7: i32,
    z8: i32,
    z9: i32,
    z10: i32,
    z11: i32,
}

var value: S = S {
    x: 17, y: 0, z0: 0, z1: 0, z2: 0, z3: 7, z4: 7, z5: 7, z6: 0, z7: 0, z8: 0, z9: 0, z10: 0, z11: 0,
};

fn main() -> i32 {
    var sum: i32 = 0;
    unsafe {
        sum = value.x + value.z3 + value.z4 + value.z5;
    }
    return sum - 38;
}
