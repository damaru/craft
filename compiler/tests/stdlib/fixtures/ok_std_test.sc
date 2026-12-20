// Runtime test for std/test: spec-named check/require helpers and seed().
use t = include(std/test.sc);
use meta = include(std/meta.sc);

pub fn main() -> i32 {
    const at = meta.Location { file: "ok_std_test.sc", line: 1, col: 1 };
    if !t.check_at(true, "ok", at) { return 1; }
    if t.check_at(false, "bad", at) { return 2; }
    if !t.expect_near(1.0, 1.0000001, 0.001) { return 3; }
    if t.expect_near(1.0, 3.0, 0.5) { return 4; }
    if t.seed() == 0 { return 5; }

    t.require(true, "must hold");
    t.require_eq(i32, &1, &1);
    t.require_ne(i32, &1, &2);
    t.require_str_eq("abc", "abc");
    const a: [3]u8 = [1, 2, 3];
    const b: [3]u8 = [1, 2, 3];
    t.require_bytes_eq(a[..], b[..]);
    t.require_near(2.0, 2.0001, 0.01);

    const s: Option(i32) = Some(9);
    if t.require_some(i32, s) != 9 { return 6; }
    const r: Result(i32, i32) = Ok(4);
    if t.require_ok(i32, i32, r) != 4 { return 7; }
    const e: Result(i32, i32) = Err(5);
    if t.require_err(i32, i32, e) != 5 { return 8; }
    return 0;
}
