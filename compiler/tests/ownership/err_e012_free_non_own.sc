// expect: E012 line 4
// q: Q12
fn bad(p: gc(i32)) -> void {
    free(p);
}
