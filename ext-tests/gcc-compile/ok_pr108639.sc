// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr108639.c
// tags: portable c89
// c-note: a ? 0 || 0 % 0 : 0 is sequenced so the division by zero
// c-note: is never evaluated, exactly as the C ternary and the
// c-note: short-circuit || leave it unevaluated (a is 0 here).
var a: c_longlong = 0;
fn main() -> i32 {
    var av: c_longlong = 0;
    unsafe {
        av = a;
    }
    var res: c_longlong = 0;
    if (av != (0 as c_longlong)) {
        res = (0 as c_longlong);
    } else {
        res = (0 as c_longlong);
    }
    unsafe {
        a = res;
    }
    var av2: c_longlong = 0;
    unsafe {
        av2 = a;
    }
    var sh: c_longlong = av2 << av2;
    unsafe {
        a = sh;
    }
    return 0;
}
