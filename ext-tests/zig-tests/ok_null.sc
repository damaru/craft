// source: refs/zig/test/behavior/null.zig
// tags: portable zig needs-libc
// c-note: Zig optionals have no SafeC spelling; modelled as (has-value i32 flag, payload) pairs and nullable ptrs where the fixture uses pointers. expect() failures become return 1; bool locals kept as i32 predicates
fn foo(has: i32, value: i32) -> i32 {
    if (has == 0) {
        return 0;
    }
    if (value > 1234) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var x_has: i32 = 1;
    var x_val: i32 = 1;
    if (x_has == 0) {
        return 1;
    }
    if (x_val == 0) {
        return 1;
    }
    var next_has: i32 = 0;
    var next_val: i32 = 0;
    var z: i32 = 1234;
    if (next_has != 0) {
        z = next_val;
    }
    if (z != 1234) {
        return 1;
    }
    var final_has: i32 = 1;
    var final_val: i32 = 13;
    var num: i32 = 0;
    if (final_has != 0) {
        num = final_val;
    }
    if (num != 13) {
        return 1;
    }
    var mb_has: i32 = 1;
    var mb_val: i32 = 1;
    if (mb_has != 0) {
        mb_val = 0;
    }
    if (mb_val != 0) {
        return 1;
    }
    var r1_has: i32 = 1;
    var r1_val: i32 = 1235;
    var fr1: i32 = foo(r1_has, r1_val);
    if (fr1 == 0) {
        return 1;
    }
    var r2_has: i32 = 0;
    var r2_val: i32 = 0;
    var fr2_has: i32 = 1;
    if (r2_has == 0) {
        fr2_has = 0;
    }
    if (fr2_has != 0) {
        return 1;
    }
    var fr3_has: i32 = 1;
    var fr3_val: i32 = foo(1, 1234);
    if (fr3_val != 0) {
        return 1;
    }
    var rt_has: i32 = 0;
    var rt_val: i32 = 0;
    var rt_out: i32 = 9876;
    if (rt_has != 0) {
        rt_out = rt_val;
    }
    var emp_has: i32 = 0;
    var baz_has: i32 = 0;
    if (emp_has != 0) {
        baz_has = 1;
    }
    if (baz_has != 0) {
        return 1;
    }
    var nonnull_has: i32 = 1;
    var baz2_has: i32 = 0;
    if (nonnull_has != 0) {
        baz2_has = 1;
    }
    if (baz2_has == 0) {
        return 1;
    }
    var ctx_has: i32 = 0;
    if (ctx_has != 0) {
        return 1;
    }
    var fld_has: i32 = 0;
    var fld_val: i32 = 0;
    if (fld_has != 0) {
        return 1;
    }
    fld_has = 1;
    fld_val = 1234;
    if (fld_val != 1234) {
        return 1;
    }
    var particle_a: c_ulonglong = 14;
    var maybe_a: c_ulonglong = 14;
    var maybe_has: i32 = 1;
    if (maybe_has != 0) {
        maybe_a += 1;
    }
    var got: c_ulonglong = 0;
    if (maybe_has != 0) {
        got = maybe_a;
    }
    if (got != 15) {
        return 1;
    }
    return 0;
}
