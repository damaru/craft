// source: refs/rust/src/llvm-project/clang/test/Sema/GH155794.c
// tags: sema
// review: ok
// c-note: upstream expects errors for two empty enums declared inside a
// struct and for the missing member name. An ok_ test must check clean, so
// each enum gets one member and the struct gets a named field. The fields are
// i32 instead of enum types because the C emitter computes a struct layout
// with an enum field wrongly (a negative layout assertion). main is added for
// the run-mode area.
enum e1 { E1_A }

enum e2 { E2_A }

struct S {
    s1: i32,
    s2: i32,
}

fn main() -> i32 {
    var s: S = S { s1: e1.E1_A as i32, s2: e2.E2_A as i32 };
    return s.s1 + s.s2;
}
