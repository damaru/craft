// macro head: the checked synonym of `comptime fn` for an expansion
// (ISS-217).  The same declaration and expansion as ok_comptime_fn_head.
// mode: run
// exit: 0
macro twice(x: i32) -> i32 { return quote { $x + $x }; }

fn main() -> i32 {
    const n: i32 = twice(21);
    if n != 42 { return 1; }
    return 0;
}
