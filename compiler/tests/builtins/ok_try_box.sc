// q: Q86 Q165
fn f() -> void {
    const r: Result(own(i32), i32) = try_box(1);
    drop(r);
}
