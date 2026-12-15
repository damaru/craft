// flags: --fuel 2000
// expect: E600 line 23
// The splice and multi-item paths charge fuel (CT-C2, the audit of the
// compile-time paths).  The interpreter charges per expression and statement,
// but the token work of an expansion -- splice.c's scan/copy/parse, the
// hygiene stamping and the item expansion of multi_item.c -- charged nothing,
// so a macro that writes `$x` twice doubled the tree it was given for a
// constant number of steps.  Ten levels of that are 1024 nodes for a source
// this size; at depth 16 the same shape took 30 s, at depth 18 eight minutes,
// all under the default budget of 10^6 steps, because the budget never saw
// the work (and each nested expansion restored the counter it inherited, so
// the tree's spend was dropped at every exit).
//
// expand_call.c now charges one step per node of the tree an expansion
// returns, on the one budget the tree shares, and one step per argument the
// boundary probes, in the same accounting the range loop and `err_fuel_agg`
// already use.  This file goes over 2000 steps at the ninth level.
comptime fn twice(x: expr) -> expr {
    return quote { $x + $x };
}

fn main() -> i32 {
    return twice(twice(twice(twice(twice(twice(twice(twice(twice(twice(1))))))))));
}
