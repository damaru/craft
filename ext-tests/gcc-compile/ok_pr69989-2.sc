// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69989-2.c
// tags: portable c89
// c-note: The first c initializer 4073709551611 does not fit c_short; it is
// c-note: spelled as its C conversion result -16389 (value modulo 2^16,
// c-note: sign-adjusted). The goto into the loop tail is kept inside unsafe,
// c-note: with the condition temp declared before the label.
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var c: [4]c_short = [-16389, 1, 4, 4];
fn fn1() -> void {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    if (av != 0) {
        unsafe {
            goto LABEL_vhvhP;
        }
    }
    while (true) {
        var dv: i32 = 0;
        while (true) {
            var bv: i32 = 0;
            unsafe {
                bv = b;
            }
            if (bv == 0) {
                break;
            }
            unsafe {
                d = (c[(bv + 3) as usize] | c[bv as usize]) as i32;
                b = b + 1;
            }
        }
        LABEL_vhvhP:
        unsafe {
            dv = d;
        }
        if (dv != 0) {
            break;
        }
    }
}
fn main() -> i32 {
    return 0;
}
