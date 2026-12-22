// q: Q139
// An array value returned by a call is not a place, so range indexing it is E306.
// expect: E306 line 6 col 19
fn mk() -> [4]i32 { return [1, 2, ..]; }
fn f() -> void {
    const s = mk()[0..2];
}
