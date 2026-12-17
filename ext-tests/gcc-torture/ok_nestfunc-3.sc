// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nestfunc-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the GNU nested functions nested_0/1/2 are lifted to
// c-note: top-level fns (SafeC has no nested functions or
// c-note: trampolines). nested_1 captures main's sum, so sum
// c-note: becomes the file-scope var sum_g, accessed in unsafe;
// c-note: the mask constant is built from a u64 local const.
var sum_g: c_long = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn nested_0(a: c_long, b: c_long) -> c_long {
    if (a > 2 * b) {
        return a - b;
    }
    return b - a;
}
fn use_fn(func: (c_long, c_long) -> c_long, a: c_long, b: c_long) -> c_long {
    return func(b, a);
}
fn nested_1(a: c_long, b: c_long) -> c_long {
    var sv: c_long = 0;
    unsafe {
        sv = sum_g;
    }
    return use_fn(nested_0, b, a) + sv;
}
fn nested_2(a: c_long, b: c_long) -> c_long {
    return nested_1(b, a);
}
fn foo_fn(a: c_long, b: c_long, func: (c_long, c_long) -> c_long) -> c_long {
    return func(a, b);
}
fn main() -> i32 {
    unsafe {
        sum_g = 0 as c_long;
    }
    for (var i: c_long = 0 as c_long; i < (10 as c_long); i += 1) {
        for (var j: c_long = 0 as c_long; j < (10 as c_long); j += 1) {
            for (var k: c_long = 0 as c_long; k < (10 as c_long); k += 1) {
                var diff: c_long = if (j > k) { j - k } else { k - j };
                var add: c_long = foo_fn(i, diff, nested_2);
                unsafe {
                    sum_g = sum_g + add;
                }
            }
        }
    }
    var sv: c_long = 0;
    unsafe {
        sv = sum_g;
    }
    const mask_u: u64 = 0xffffffff;
    const exp_u: u64 = 0xbecfcbf5;
    if (((sv as c_ulonglong) & (mask_u as c_ulonglong)) != (exp_u as c_ulonglong)) {
        abort();
    }
    exit(0);
    return 0;
}
