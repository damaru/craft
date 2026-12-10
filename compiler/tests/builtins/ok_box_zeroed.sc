// q: Q52 Q86 Q165
struct S { a: i32, b: u64 }
fn f() -> void {
    const p: own(S) = box_zeroed(S);
    free(p);
}
