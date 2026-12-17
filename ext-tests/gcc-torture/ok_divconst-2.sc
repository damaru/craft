// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divconst-2.c
// tags: portable c89 needs-libc
// c-note: the divisor -0x7fffffffL - 1 is built as 0 - 2147483647 - 1 in
// c_long. The nums table becomes a local array in main and the
// c-note: sizeof(nums) / sizeof(nums[0]) loop bound folds to 3.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: c_long) -> c_long {
    var d: c_long = (0 as c_long) - (2147483647 as c_long) - (1 as c_long);
    return x / d;
}
fn r(x: c_long) -> c_long {
    var d: c_long = (0 as c_long) - (2147483647 as c_long) - (1 as c_long);
    return x % d;
}
fn std_eqn(num: c_long, denom: c_long, quot: c_long, rem: c_long) -> c_long {
    var d: c_long = (0 as c_long) - (2147483647 as c_long) - (1 as c_long);
    if (quot * d + rem == num) {
        return 1 as c_long;
    }
    return 0 as c_long;
}
fn main() -> i32 {
    var d: c_long = (0 as c_long) - (2147483647 as c_long) - (1 as c_long);
    var nums: [3]c_long = [0 as c_long - 1 as c_long, 2147483647 as c_long, (0 as c_long) - (2147483647 as c_long) - (1 as c_long)];
    for (var i: i32 = 0; i < 3; i += 1) {
        if (std_eqn(nums[i], d, f(nums[i]), r(nums[i])) == (0 as c_long)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
