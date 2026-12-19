// expect: E316 line 6
// q: Q125
fn bad() -> i32 {
    return select {
        timeout(10ms) => { 1 }
        timeout(20ms) => { 2 }
        default => { 0 }
    };
}
