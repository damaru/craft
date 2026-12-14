// source: refs/rust/src/llvm-project/clang/test/Sema/fallthrough-attr.c
// tags: sema c11
// review: ok
// c-note: upstream is -verify for -Wimplicit-fallthrough across
// gnu89/gnu99/c99/c11/c2x builds: case 0 and case 1 fall through without
// annotation (the expected warnings below them), case 1 then has an
// explicit __attribute__((fallthrough)) before case 2. SafeC has no
// attributes and match arms do not fall through, so the attribute is
// dropped and the shared tail is repeated in each arm (case 0 runs all
// three increments, case 1 runs two, case 2 runs one). The parameter n
// is copied to a local r because assigning to a parameter is E003.
// Added main for run mode (upstream is -fsyntax-only, no main).
fn fallthrough_attribute_spelling(n: i32) -> i32 {
    var r: i32 = n;
    match (r) {
        0 => {
            r += 1;
            r += 1;
            r += 1;
        }
        1 => {
            r += 1;
            r += 1;
        }
        2 => {
            r += 1;
        }
        default => {}
    }
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (fallthrough_attribute_spelling(0) != 3) { bad += 1; }
    if (fallthrough_attribute_spelling(1) != 3) { bad += 1; }
    if (fallthrough_attribute_spelling(2) != 3) { bad += 1; }
    if (fallthrough_attribute_spelling(7) != 7) { bad += 1; }
    return bad;
}
