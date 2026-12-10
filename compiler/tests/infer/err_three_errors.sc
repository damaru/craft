// expect: E305 line 6 col 6
// expect: E311 line 7 col 27
// expect: E312 line 12 col 16
// Three independent inference errors are all reported.
fn sink(s: []i32) -> i32 { return 0; }
fn a(x) -> i32 { return sink(x); }
fn b() -> i32 { const z = []; return 0; }
fn c(x) {
    if true {
        return x;
    } else {
        return [x];
    }
}
