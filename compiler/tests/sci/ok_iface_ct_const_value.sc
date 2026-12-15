// dump: sci
// The values of the private constants a public `comptime fn` reaches. Each `(val V)`
// names the width and the signedness the value itself carries, so a 64-bit
// unsigned constant above 2^31 cannot come back as `isize`/`usize` (a
// different width on a 32-bit target, and the wrong signedness).

const PICK: bool = true;
const LIMIT: i32 = 41;
const BIG: u64 = (1 as u64) << 40;

pub comptime fn pick(v: i32) -> i32 {
    return quote { when (PICK) { $v + LIMIT } else { $v } };
}

pub comptime fn wide(v: u64) -> u64 { return quote { $v + BIG }; }
