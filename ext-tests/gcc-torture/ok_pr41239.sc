// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41239.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the empty asm volatile clobbers in fn1/fn2/fn3/fn4 are
// c-note: dropped (no effect on the values); variadic fn2/fn4 are
// c-note: concretized to the single argument main's path passes
// c-note: (fn4's string, fn2's first int; fn4 is still evaluated
// c-note: before the fn2 call, as in C). __func__ becomes the
// c-note: literal array for "test"; string literals become c_char
// c-note: arrays passed as ptr const c_char. The format attribute
// c-note: is dropped. fn2 exits when its argument is nonzero, so
// c-note: the division by zero in test is unreachable as in C.
// c-note: Field access through the struct pointer is in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct S_s {
    nargs: c_short,
    arg: [2]c_ulong
}
fn fn1(x: i32, y: ptr const c_char, z: i32, w: ptr const c_char, v: ptr const c_char) -> c_char {
    return x as c_char;
}
fn fn3(x: i32) -> i32 {
    return x;
}
fn fn4(x: ptr const c_char) -> i32 {
    var xp: ptr const c_char = x;
    var r: i32 = 0;
    unsafe {
        r = (*xp) as i32;
    }
    return r;
}
fn fn2(x: i32) -> void {
    if (x != 0) {
        exit(0);
    }
}
fn testf(x: ptr S_s) -> c_ulong {
    var xp: ptr S_s = x;
    var arg1: c_ulong = 0;
    var arg2: c_long = 0;
    unsafe {
        arg1 = (*xp).arg[0];
        arg2 = (*xp).arg[1] as c_long;
    }
    var foo_s: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0];
    var func_s: [5]c_char = ['t' as c_char, 'e' as c_char, 's' as c_char, 't' as c_char, 0];
    var dz_s: [17]c_char = ['d' as c_char, 'i' as c_char, 'v' as c_char, 'i' as c_char, 's' as c_char, 'i' as c_char, 'o' as c_char, 'n' as c_char, ' ' as c_char, 'b' as c_char, 'y' as c_char, ' ' as c_char, 'z' as c_char, 'e' as c_char, 'r' as c_char, 'o' as c_char, 0];
    if (arg2 == 0) {
        var cond: c_char = fn1(20, (&foo_s[0]) as ptr const c_char, 924, (&func_s[0]) as ptr const c_char, null);
        if ((cond as i32) != 0) {
            var v4: i32 = fn4((&dz_s[0]) as ptr const c_char);
            fn2(fn3(33751810));
        }
    }
    return ((arg1 as c_long) / arg2) as c_ulong;
}
fn main() -> i32 {
    var s: S_s = S_s { nargs: 2, arg: [5, 0] };
    testf((&s) as ptr S_s);
    abort();
    return 0;
}
