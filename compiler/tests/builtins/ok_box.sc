// q: Q86 Q165
fn f() -> void {
    const p: own(i32) = box(1);
    free(p);
}
