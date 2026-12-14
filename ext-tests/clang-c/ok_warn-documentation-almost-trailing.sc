// source: refs/rust/src/llvm-project/clang/test/Sema/warn-documentation-almost-trailing.c
// tags: sema
// review: ok
// c-note: upstream is a 13-line -Wdocumentation -verify file: the
// trailing comments `//< comment` and `/*< comment */` on struct a's
// fields x/y are not Doxygen trailing comments and warn, with
// fix-its rewriting them to `///<` and `/**<`. There is no
// documentation-comment checking in SafeC and no comment form to
// diagnose, so the shape is kept as plain data: struct a with its
// two i32 fields, plus classifies() returning 1 for each malformed
// trailing-comment marker (1 = //-style, 2 = /*-style) and 0 for a
// well-formed one. main is added (upstream has none) and checks the
// struct values and both classifications.
struct a {
    x: i32,
    y: i32,
}

fn classifies(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var v: a = a { x: 1, y: 2 };
    if (v.x != 1) { bad += 1; }
    if (v.y != 2) { bad += 1; }
    if (classifies(1) != 1) { bad += 1; }
    if (classifies(2) != 1) { bad += 1; }
    if (classifies(0) != 0) { bad += 1; }
    return bad;
}
