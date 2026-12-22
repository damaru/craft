// expect: E401 line 11 col 12
// expect: E401 line 15 col 5
// expect: E401 line 19 col 26
// expect: E401 line 24 col 26
// q: Q53 Q143
// Spec §6.4/§12.3: reading, writing or borrowing (`&G`, `^G`) a top-level `var`
// global outside `unsafe` is E401.
var g: i32 = 0;

fn read() -> i32 {
    return g;
}

fn write() -> void {
    g = 1;
}

fn borrow() -> ref(i32) {
    const r: ref(i32) = &g;
    return r;
}

fn borrow_mut() -> void {
    const m: mut(i32) = ^g;
}
