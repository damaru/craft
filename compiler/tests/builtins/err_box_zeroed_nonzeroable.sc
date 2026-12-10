// expect: E301 line 5 col 34
// q: Q52 Q86 Q165
struct N { r: ref(i32) }
fn f() -> void {
    const p: own(N) = box_zeroed(N);
}
