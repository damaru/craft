// expect: E400 line 10 col 5
// expect: E400 line 14 col 6
// q: Q83 Q120
// The accept cases must not become a hole: the same write outside `unsafe` is
// still rejected, with E400 (an unsafe operation outside an `unsafe` block,
// language.md §12.4), not with E003 (a write to an immutable binding).
struct S { x: i32 }

fn set(p: ptr(i32)) -> void {
    *p = 5;
}

fn set_field(p: ptr(S)) -> void {
    p.x = 5;
}
