// q: Q77
// Writing an element of a `const` array is E003.
// expect: E003 line 6 col 6
fn f() -> void {
    const a: [4]i32 = [1, 2, ..];
    a[0] = 5;
}
