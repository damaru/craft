// expect: E311 line 4 col 15
// An empty array literal has no element type to infer.
fn f() -> i32 {
    const z = [];
    return 0;
}
