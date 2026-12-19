// expect: E317 line 9
// q: Q125
fn f1() -> Result(i32, i32) { return Ok(1); }
fn f2() -> Result(i32, bool) { return Ok(2); }

fn bad() -> void {
    const r = scope {
        const a = start f1();
        const b = start f2();
        0
    };
}
