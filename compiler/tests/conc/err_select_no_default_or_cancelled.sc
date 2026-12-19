// expect: E316 line 4
// q: Q125
fn bad() -> i32 {
    return select {
        timeout(10ms) => { 1 }
    };
}
