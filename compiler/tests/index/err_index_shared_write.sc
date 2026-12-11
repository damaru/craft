// q: Q77
// A shared reference to an array is read-only, so the element write is E003.
// expect: E003 line 5 col 6
fn f(r: ref([4]i32)) -> void {
    r[0] = 5;
}
