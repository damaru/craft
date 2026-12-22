// flags: --require=assumed
// expect: E513 line 7
// q: Q89
unsafe fn raw_op(x: u8) -> u8 { return x; }

fn f(x: u8) -> u8
    requires(raw_op(x) == x)
{
    return x;
}
