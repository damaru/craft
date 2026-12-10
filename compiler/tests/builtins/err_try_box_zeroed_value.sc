// expect: E308 line 5 col 48
// q: Q52 Q86 Q165
fn f() -> void {
    var x: i32 = 0;
    const r: Option(own(i32)) = try_box_zeroed(x);
}
