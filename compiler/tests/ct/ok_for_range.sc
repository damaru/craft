// mode: run
// `for` in compile-time code: a range loop and an array loop (CT-H8).
//
// The range path read a "range value" that no code produced and that stored
// the low bound in `as.i` and the high bound in `as.u` -- the same union slot,
// so the second write overwrote the first -- and the array path never bound
// the loop variable at all: `for i in e` keeps its binder in `st->def`, not in
// `st->pat`.  A range loop failed with "expression kind 36 is not supported in
// compile-time code yet" and an array loop with "E511: 'i' has no
// compile-time value".
//
// Both paths now charge fuel per iteration (`err_fuel_range.sc` proves a long
// loop is stopped) and stop on `return`.
use m = include("../../std/meta.sc");

comptime fn sum(n: i32) -> i32 {
    var s: i32 = 0;
    for i in 0..n {
        s = s + i;
    }
    return s;
}

comptime fn sum_inclusive(n: u8) -> u8 {
    var s: u8 = 0;
    for i in (0 as u8)..=(n as u8) {
        s = s + i;
    }
    return s;
}

comptime fn sum_array() -> i32 {
    const a: [3]i32 = [10, 20, 12];
    var s: i32 = 0;
    for v in a {
        s = s + v;
    }
    return s;
}

comptime fn early_return() -> i32 {
    for i in 0..100 {
        if i == 3 {
            return 99;
        }
    }
    return 1;
}

comptime fn with_break() -> i32 {
    var s: i32 = 0;
    for i in 0..100 {
        if i == 3 {
            break;
        }
        s = s + i;
    }
    return s;
}

comptime fn with_continue() -> i32 {
    var s: i32 = 0;
    for i in 0..5 {
        if i == 2 {
            continue;
        }
        s = s + i;
    }
    return s;
}

comptime fn empty_range() -> i32 {
    var s: i32 = 7;
    for i in 5..5 {
        s = s + i;
    }
    return s;
}

m.assert(sum(4) == 6, "0..4 sums to 6");
m.assert(sum_inclusive(3) == 6, "0..=3 sums to 6 in u8");
m.assert(sum_array() == 42, "an array loop binds each element");
m.assert(early_return() == 99, "a return inside a for ends the call");
m.assert(with_break() == 3, "break leaves the loop");
m.assert(with_continue() == 8, "continue skips one iteration");
m.assert(empty_range() == 7, "an empty range runs no iterations");

fn main() -> i32 {
    return 0;
}
