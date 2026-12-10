// expect: E301 line 6 col 5
// q: Q52
struct N { p: own(i32) }

fn f() -> void {
    const x: N;
}
