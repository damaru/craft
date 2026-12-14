// source: refs/zig/test/behavior/optional.zig
// tags: portable zig needs-libc
// c-note: Zig optionals modelled as (has i32 flag, payload) pairs; optional pointers as nullable ptr; sampling the fixture's observable checks: param unwrap 1234, zero-size-struct ptr non-null, nullable ptr equality, optional-error equality via codes, orelse defaults, nested orelse, modified-payload compare, C-pointer orelse. error unions / slices / comptime-only limbs dropped (no SafeC spelling); expect() failures become return 1
fn foo_opt(has: i32, value: i32) -> i32 {
    if (has == 0) {
        return 1;
    }
    if (value == 1234) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    if (foo_opt(1, 1234) == 0) {
        return 1;
    }
    var number: i32 = 1234;
    var x: ptr i32 = null;
    var y: ptr i32 = null;
    if (x != y) {
        return 1;
    }
    y = (&number) as ptr i32;
    if (x == y) {
        return 1;
    }
    if (x == ((&number) as ptr i32)) {
        return 1;
    }
    x = y;
    if (x != y) {
        return 1;
    }
    var emptyv: i32 = 0;
    var ep: ptr i32 = (&emptyv) as ptr i32;
    if (ep == null) {
        return 1;
    }
    var e1_has: i32 = 0;
    var e2_has: i32 = 0;
    if (e1_has != e2_has) {
        return 1;
    }
    var ea_has: i32 = 1;
    var ea_val: i32 = 1;
    var eb_has: i32 = 1;
    var eb_val: i32 = 1;
    if (ea_has != eb_has) {
        return 1;
    }
    if (ea_val != eb_val) {
        return 1;
    }
    var ec_val: i32 = 2;
    if (ea_val == ec_val) {
        return 1;
    }
    var oe_has: i32 = 0;
    var oe_val: i32 = 77;
    var dflt: i32 = 42;
    var got: i32 = dflt;
    if (oe_has != 0) {
        got = oe_val;
    }
    if (got != 42) {
        return 1;
    }
    var n1_has: i32 = 0;
    var n2_has: i32 = 1;
    var n2_val: i32 = 9;
    var ngot: i32 = 5;
    if (n2_has != 0) {
        ngot = n2_val;
    } else {
        ngot = dflt;
    }
    if (ngot != 9) {
        return 1;
    }
    var cp: ptr i32 = null;
    var cgot_has: i32 = 0;
    if (cp != null) {
        cgot_has = 1;
    }
    if (cgot_has != 0) {
        return 1;
    }
    return 0;
}
