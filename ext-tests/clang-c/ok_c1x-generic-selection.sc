// source: refs/rust/src/llvm-project/clang/test/Parser/c1x-generic-selection.c
// tags: parser c11
// review: ok
// c-note: upstream expects errors for malformed _Generic (missing paren/comma/
// colon, duplicate default) and checks _Generic with enum associations
// (PR45726 named enum E, PR39979 anonymous enum). SafeC has no _Generic, so
// the malformed forms are dropped and the enum-association selections become
// plain match/branching on the controlling value returning n or 0: bar/baz
// keep their enum tags (the anonymous enum becomes a named dummy enum, enum
// fields fail as i32 so the enums are only referenced as tags... their
// enumerator e is read via a named enum), and the well-formed selection shape
// is match on 0. main is added (C test has none).
enum E {
    e
}

enum EAnon {
    e_unused
}

fn foo() -> i32 {
    var v: i32 = 0;
    match (0) {
        0 => { v = 1; }
        default => { v = 0; }
    }
    return v;
}

fn bar(n: i32) -> i32 {
    var ev: E = E.e;
    var r: i32 = 0;
    match (ev as i32) {
        0 => { r = n; }
        default => { r = 0; }
    }
    return r;
}

fn baz(n: i32) -> i32 {
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 1) { bad += 1; }
    if (bar(9) != 9) { bad += 1; }
    if (baz(4) != 4) { bad += 1; }
    if ((E.e as i32) != 0) { bad += 1; }
    if ((EAnon.e_unused as i32) != 0) { bad += 1; }
    return bad;
}
